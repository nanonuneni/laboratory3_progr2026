#include "wav_utils.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif


int16_t clamp_audio(int value) {
    return static_cast<int16_t>(std::clamp(value, -32768, 32767));
}


bool read_wav(const std::string& path, std::vector<int16_t>& data, uint32_t& rate) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file for reading: " << path << std::endl;
        return false;
    }

    WavHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(WavHeader));

    if (header.numChannels != 1 || header.bitsPerSample != 16) {
        std::cerr << "Error: 16-bit mono WAV required!" << std::endl;
        return false;
    }

    rate = header.sampleRate;
    size_t numSamples = header.subchunk2Size / sizeof(int16_t);
    data.resize(numSamples);
    file.read(reinterpret_cast<char*>(data.data()), header.subchunk2Size);
    return true;
}

bool write_wav(const std::string& path, const std::vector<int16_t>& data, uint32_t rate) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file for writing: " << path << std::endl;
        return false;
    }

    WavHeader header;
    header.chunkId[0]='R'; header.chunkId[1]='I'; header.chunkId[2]='F'; header.chunkId[3]='F';
    header.format[0]='W'; header.format[1]='A'; header.format[2]='V'; header.format[3]='E';
    header.subchunk1Id[0]='f'; header.subchunk1Id[1]='m'; header.subchunk1Id[2]='t'; header.subchunk1Id[3]=' ';
    header.subchunk1Size = 16;
    header.audioFormat = 1;
    header.numChannels = 1;
    header.sampleRate = rate;
    header.bitsPerSample = 16;
    header.byteRate = rate * 1 * 2;
    header.blockAlign = 1 * 2;
    header.subchunk2Id[0]='d'; header.subchunk2Id[1]='a'; header.subchunk2Id[2]='t'; header.subchunk2Id[3]='a';
    header.subchunk2Size = static_cast<uint32_t>(data.size() * sizeof(int16_t));
    header.chunkSize = 36 + header.subchunk2Size;

    file.write(reinterpret_cast<const char*>(&header), sizeof(WavHeader));
    file.write(reinterpret_cast<const char*>(data.data()), header.subchunk2Size);
    return true;
}

bool make_sine(const std::string& path, double freq, double seconds, double amp, uint32_t rate) {
    size_t numSamples = static_cast<size_t>(rate * seconds);
    std::vector<int16_t> data(numSamples);

    for (size_t i = 0; i < numSamples; ++i) {
        double val = 32767.0 * amp * std::sin(2.0 * M_PI * freq * i / rate);
        data[i] = clamp_audio(static_cast<int>(std::round(val)));
    }

    return write_wav(path, data, rate);
}

void change_volume(std::vector<int16_t>& data, double factor) {
    for (size_t i = 0; i < data.size(); ++i) {
        double val = data[i] * factor;
        data[i] = clamp_audio(static_cast<int>(std::round(val)));
    }
}

std::pair<std::vector<int16_t>, uint32_t> decimate(const std::vector<int16_t>& data, uint32_t rate, int N) {
    std::vector<int16_t> new_data;
    new_data.reserve(data.size() / N);
    
    for (size_t i = 0; i < data.size(); i += N) {
        new_data.push_back(data[i]);
    }
    
    return {new_data, rate / N};
}