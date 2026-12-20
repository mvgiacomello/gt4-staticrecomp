// Port (macOS): audio output of the system interface on SDL3's audio device. The game queues blocks in order
// (waveOutWrite) and waits for the event of waveOutOpen; SDL pulls data on its audio thread, and a block
// that has reached the device counts as played.
#include "host_macos_state.hpp"

#include <cstring>
#include <deque>
#include <mutex>
#include <atomic>
#include <vector>

namespace gt4::host {

struct AudioDevice {
  SDL_AudioStream *stream = nullptr;
  HANDLE event = nullptr;
  std::mutex mutex;
  std::deque<std::pair<WAVEHDR *, std::size_t>> queue;  // a block and how much of it the device took
};

// The menu's master volume (0..1). The stream pointer is published for set_master_volume(), which
// never runs under a queue mutex: SDL's audio thread calls feed() with its stream lock held.
std::atomic<SDL_AudioStream *> g_volume_stream{nullptr};
std::atomic<float> g_master_volume{1.0f};

void set_master_volume(float volume) {
  if (volume < 0.0f) volume = 0.0f;
  if (volume > 1.0f) volume = 1.0f;
  g_master_volume.store(volume);
  SDL_AudioStream *stream = g_volume_stream.load();
  if (stream) SDL_SetAudioStreamGain(stream, volume);
}

// Called by SDL when the stream wants more data: fills from the queued blocks, then silence.
static void SDLCALL feed(void *userdata, SDL_AudioStream *stream, int wanted, int) {
  auto *device = static_cast<AudioDevice *>(userdata);
  std::lock_guard<std::mutex> lock(device->mutex);
  std::vector<std::uint8_t> data;
  bool played = false;
  while (wanted > 0 && !device->queue.empty()) {
    auto &[header, offset] = device->queue.front();
    const std::size_t remaining = header->dwBufferLength > offset ? header->dwBufferLength - offset : 0;
    const std::size_t take = std::min(remaining, static_cast<std::size_t>(wanted));
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(header->lpData) + offset;
    data.insert(data.end(), bytes, bytes + take);
    offset += take;
    wanted -= static_cast<int>(take);
    if (offset >= header->dwBufferLength) {
      header->dwFlags = (header->dwFlags | WHDR_DONE) & ~WHDR_INQUEUE;
      device->queue.pop_front();
      played = true;
    }
    if (take == 0) break;
  }
  if (wanted > 0) data.resize(data.size() + static_cast<std::size_t>(wanted), 0);  // digital silence
  if (!data.empty()) SDL_PutAudioStreamData(stream, data.data(), static_cast<int>(data.size()));
  if (played) SetEvent(device->event);
}

} // namespace gt4::host

UINT waveOutGetNumDevs() { return SDL_InitSubSystem(SDL_INIT_AUDIO) ? 1u : 0u; }

MMRESULT waveOutOpen(HWAVEOUT *device, UINT, const WAVEFORMATEX *format, DWORD_PTR event, DWORD, DWORD) {
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return MMSYSERR_BADDEVICEID;
  auto *opened = new gt4::host::AudioDevice();
  opened->event = reinterpret_cast<HANDLE>(event);
  SDL_AudioSpec spec{};
  spec.freq = static_cast<int>(format->nSamplesPerSec);
  spec.format = format->wBitsPerSample == 16 ? SDL_AUDIO_S16LE : SDL_AUDIO_U8;
  spec.channels = static_cast<int>(format->nChannels);
  opened->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, gt4::host::feed, opened);
  if (opened->stream == nullptr) { delete opened; return MMSYSERR_BADDEVICEID; }
  gt4::host::g_volume_stream.store(opened->stream);
  SDL_SetAudioStreamGain(opened->stream, gt4::host::g_master_volume.load());  // before the queue mutex exists: safe
  *device = opened;
  return MMSYSERR_NOERROR;
}

MMRESULT waveOutPrepareHeader(HWAVEOUT, WAVEHDR *header, UINT) { header->dwFlags |= WHDR_PREPARED; return MMSYSERR_NOERROR; }
MMRESULT waveOutUnprepareHeader(HWAVEOUT, WAVEHDR *header, UINT) { header->dwFlags &= ~WHDR_PREPARED; return MMSYSERR_NOERROR; }

MMRESULT waveOutWrite(HWAVEOUT device, WAVEHDR *header, UINT) {
  if (device == nullptr) return MMSYSERR_BADDEVICEID;
  auto *opened = static_cast<gt4::host::AudioDevice *>(device);
  // SDL is never called under the queue lock: SDL's audio thread calls feed() with the stream locked.
  {
    std::lock_guard<std::mutex> lock(opened->mutex);
    header->dwFlags = (header->dwFlags | WHDR_PREPARED | WHDR_INQUEUE) & ~WHDR_DONE;
    opened->queue.emplace_back(header, 0);
  }
  SDL_ResumeAudioStreamDevice(opened->stream);
  return MMSYSERR_NOERROR;
}

MMRESULT waveOutReset(HWAVEOUT device) {
  if (device == nullptr) return MMSYSERR_BADDEVICEID;
  auto *opened = static_cast<gt4::host::AudioDevice *>(device);
  {
    std::lock_guard<std::mutex> lock(opened->mutex);
    for (const auto &[header, offset] : opened->queue) header->dwFlags = (header->dwFlags | WHDR_DONE) & ~WHDR_INQUEUE;
    opened->queue.clear();
  }
  SDL_ClearAudioStream(opened->stream);
  SetEvent(opened->event);
  return MMSYSERR_NOERROR;
}

MMRESULT waveOutClose(HWAVEOUT device) {
  if (device == nullptr) return MMSYSERR_BADDEVICEID;
  auto *opened = static_cast<gt4::host::AudioDevice *>(device);
  if (gt4::host::g_volume_stream.load() == opened->stream)
    gt4::host::g_volume_stream.store(nullptr);
  SDL_DestroyAudioStream(opened->stream);
  delete opened;
  return MMSYSERR_NOERROR;
}

MMRESULT waveOutGetErrorTextA(MMRESULT result, LPSTR text, UINT size) {
  const char *description = result == MMSYSERR_NOERROR ? "no error" : "the audio device reported an error";
  std::snprintf(text, size, "%s", description);
  return MMSYSERR_NOERROR;
}

// The game waits for its audio event with a timeout; input does not wake it on macOS.
DWORD MsgWaitForMultipleObjects(DWORD count, const HANDLE *handles, BOOL, DWORD milliseconds, DWORD) {
  return count > 0 ? WaitForSingleObject(handles[0], milliseconds) : WAIT_TIMEOUT;
}
