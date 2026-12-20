#pragma once
// Match Phrase gain while retaining untouched 8-bit project values.
static constexpr int volumeShown(int raw) { return (raw*127+127)/255; }
static constexpr int volumeRaw(int value) { return (value*255+63)/127; }
