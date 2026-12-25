#include "export.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "playback.h"

struct WAVHeader {
  char riff[4];
  uint32_t fileSize;
  char wave[4];
  char fmt[4];
  uint32_t fmtSize;
  uint16_t audioFormat;
  uint16_t channels;
  uint32_t sampleRate;
  uint32_t byteRate;
  uint16_t blockAlign;
  uint16_t bitsPerSample;
  char data[4];
  uint32_t dataSize;
};

static bool writeWAVHeader(FILE* file, int sampleRate, int channels, int bitDepth, uint32_t dataSize) {
  WAVHeader header;

  memcpy(header.riff, "RIFF", 4);
  header.fileSize = 36 + dataSize;
  memcpy(header.wave, "WAVE", 4);
  memcpy(header.fmt, "fmt ", 4);
  header.fmtSize = 16;
  header.audioFormat = (bitDepth == 32) ? 3 : 1;
  header.channels = channels;
  header.sampleRate = sampleRate;
  header.bitsPerSample = bitDepth;
  header.byteRate = sampleRate * channels * (bitDepth / 8);
  header.blockAlign = channels * (bitDepth / 8);
  memcpy(header.data, "data", 4);
  header.dataSize = dataSize;

  return fwrite(&header, sizeof(header), 1, file) == 1;
}

///////////////////////////////////////////////////////////////////////////////
// ExporterWAV
///////////////////////////////////////////////////////////////////////////////

ExporterWAV::ExporterWAV(const char* path, Project* project, int startRow, int sampleRate, int bitDepth, float mixVolume, bool stems)
  : Exporter(project, startRow) {
  this->sampleRate = sampleRate;
  this->bitDepth = bitDepth;
  this->stems = stems;
  channels = 2;
  firstSongRow = startRow;
  currentTrack = 0;
  renderBuffersReady = false;
  fileCount = stems ? project->tracksCount : 1;
  if (fileCount < 1 || fileCount > PROJECT_MAX_TRACKS || strlen(path) >= sizeof(basePath)) return;
  strcpy(basePath, path);

  renderBuffer = (float*)malloc(sizeof(float) * sampleRate * channels);
  if (!renderBuffer) return;
  for (int i = 0; i < fileCount; i++) {
    char fname[sizeof(basePath)];
    if (!outputPath(i, fname, sizeof(fname))) return;
    // Export names are allocated as unused. Never truncate an earlier take
    // on a name collision. Android document providers can ignore exclusive mode.
    if (FILE* existing = fopen(fname, "rb")) {
      fclose(existing);
      return;
    }
#if defined(__linux__)
    files[i] = fopen(fname, "wbx");
#else
    files[i] = fopen(fname, "wb");
#endif
    if (!files[i]) return;
    ++opened;
    if (!writeWAVHeader(files[i], sampleRate, channels, bitDepth, 0)) return;
  }

  chipnomadInitChips(chipnomadState, sampleRate, NULL);
  chipnomadSetQuality(chipnomadState, ChipNomadQuality::best);
  chipnomadState->mixVolume = mixVolume;
  int renderFrames = sampleRate;
  if (chipnomadState->audioProject.tickRate > 1.0f) {
    renderFrames = (int)(sampleRate / chipnomadState->audioProject.tickRate) + 1;
  }
  renderBuffersReady = chipnomadReserveRenderBuffers(chipnomadState, renderFrames) == 0;

  if (stems) {
    chipnomadState->stemInteractionSource = project->grooveSettings.interaction[0].source;
    for (int t = 0; t < PROJECT_MAX_TRACKS; t++) {
      chipnomadState->playbackState.trackEnabled[t] = (t == 0) ? 1 : 0;
    }
  }
}

int ExporterWAV::next() {
  if (!renderBuffersReady || currentTrack >= fileCount) return -1;
  int samplesRendered = chipnomadRender(chipnomadState, renderBuffer, sampleRate);

  if (samplesRendered > 0) {
    const uint64_t bytes = uint64_t(samplesRendered) * channels * (bitDepth / 8);
    // Classic RIFF size includes 36 bytes in addition to the PCM data.
    if (bytes + dataBytes[currentTrack] + 36 > UINT32_MAX) {
      renderBuffersReady = false;
      return -1;
    }
    if (!writeSamples(files[currentTrack], renderBuffer, samplesRendered) || ferror(files[currentTrack])) {
      renderBuffersReady = false;
      return -1;
    }
    dataBytes[currentTrack] += uint32_t(bytes);
  }

  if (samplesRendered < sampleRate) {
    if (stems) {
      currentTrack++;
      if (currentTrack >= fileCount) {
        return -1;
      }
      chipnomadState->stemInteractionSource =
        chipnomadState->audioProject.grooveSettings.interaction[currentTrack].source;
      playbackStartSong(&chipnomadState->playbackState, firstSongRow, 0, 0);
      for (int t = 0; t < PROJECT_MAX_TRACKS; t++) {
        chipnomadState->playbackState.trackEnabled[t] = (t == currentTrack) ? 1 : 0;
      }
    } else {
      return -1;
    }
  }

  return ++renderedSeconds;
}

bool ExporterWAV::outputPath(int track, char* out, size_t size) const {
  int n = stems ? snprintf(out, size, "%s-%02d.wav", basePath, track + 1)
                : snprintf(out, size, "%s", basePath);
  return n >= 0 && size_t(n) < size;
}

int ExporterWAV::finish() {
  bool ok = renderBuffersReady;
  for (int i = 0; i < opened; ++i) {
    FILE* f = files[i];
    if (ok && (fflush(f) != 0 || fseek(f, 0, SEEK_SET) != 0 ||
               !writeWAVHeader(f, sampleRate, channels, bitDepth, dataBytes[i]) || ferror(f)))
      ok = false;
    if (fclose(f) != 0) ok = false;
    files[i] = nullptr;
  }
  // Release ownership only once the entire set was finalized successfully.
  if (ok) opened = 0;
  cancel();
  return ok ? 0 : -1;
}

void ExporterWAV::cancel() {
  for (int i = 0; i < opened; ++i) {
    if (files[i]) fclose(files[i]);
    char fname[sizeof(basePath)];
    if (outputPath(i, fname, sizeof(fname))) remove(fname);
  }
  opened = 0;
  renderBuffersReady = false;
  free(renderBuffer);
  renderBuffer = nullptr;
}

bool ExporterWAV::writeSamples(FILE* f, float* buffer, int samples) {
  if (bitDepth == 16) {
    for (int i = 0; i < samples * channels; i++) {
      int sample = (int)(buffer[i] * 32767.0f);
      if (sample > 32767) sample = 32767;
      if (sample < -32768) sample = -32768;
      int16_t finalSample = (int16_t)sample;
      if (fwrite(&finalSample, sizeof(int16_t), 1, f) != 1) return false;
    }
  } else if (bitDepth == 24) {
    for (int i = 0; i < samples * channels; i++) {
      int sample = (int)(buffer[i] * 8388607.0f);
      if (sample > 8388607) sample = 8388607;
      if (sample < -8388608) sample = -8388608;
      uint8_t bytes[3] = {(uint8_t)(sample & 0xFF), (uint8_t)((sample >> 8) & 0xFF), (uint8_t)((sample >> 16) & 0xFF)};
      if (fwrite(bytes, 3, 1, f) != 1) return false;
    }
  } else if (bitDepth == 32) {
    size_t count = size_t(samples) * channels;
    return fwrite(buffer, sizeof(float), count, f) == count;
  } else {
    return false;
  }
  return true;
}
