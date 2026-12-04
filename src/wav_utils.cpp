#include "wav_utils.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <algorithm>
#include <cstring> // Для memcmp и memcpy

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Clamp value to 16-bit signed range
int16_t clamp_audio(int value) {
    return static_cast<int16_t>(std::clamp(value, -32768, 32767));
}

// Helper: Convert raw bytes of a sample to int16_t based on bit depth
static int16_t convert_sample_to_int16(const uint8_t* ptr, uint16_t bitsPerSample) {
    if (bitsPerSample == 8) {
        // 8-bit is Unsigned (0..255). Center is 128. Scale to 16-bit range.
        uint8_t u8 = ptr[0];
        int16_t s8 = static_cast<int16_t>(u8) - 128; 
        return static_cast<int16_t>(s8 * 256); 
    } 
    else if (bitsPerSample == 16) {
        int16_t val;
        std::memcpy(&val, ptr, 2);
        return val;
    } 
    else if (bitsPerSample == 24) {
        // 24-bit Little-Endian Signed Int
        int32_t raw = (ptr[2] << 16) | (ptr[1] << 8) | ptr[0];
        // Sign extension
        if (raw & 0x00800000) {
            raw |= 0xFF000000;
        }
        // Shift down by 8 bits to fit ~16-bit range
        return static_cast<int16_t>(std::clamp(raw >> 8, -32768, 32767));
    } 
    else if (bitsPerSample == 32) {
        // 32-bit Integer PCM
        int32_t raw;
        std::memcpy(&raw, ptr, 4);
        // Shift down by 16 bits
        return static_cast<int16_t>(std::clamp(raw >> 16, -32768, 32767));
    }
    
    std::cerr << "Warning: Unsupported bit depth " << bitsPerSample << ". Returning 0." << std::endl;
    return 0;
}

// Read WAV file (supports any PCM -> converts to Mono 16-bit internally)
bool read_wav(const std::string& path, std::vector<int16_t>& data, uint32_t& rate) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: cannot open file for reading: " << path << std::endl;
        return false;
    }

    WavHeader header;
    file.read(reinterpret_cast<char*>(&header), sizeof(WavHeader));

    // Check RIFF/WAVE signature
    if (std::memcmp(header.chunkId, "RIFF", 4) != 0 || 
        std::memcmp(header.format, "WAVE", 4) != 0) {
        std::cerr << "Error: Not a valid RIFF/WAVE file." << std::endl;
        return false;
    }

    // Check PCM format (audioFormat == 1)
    if (header.audioFormat != 1) {
        std::cerr << "Error: Only uncompressed PCM WAV files are supported! Found format: " << header.audioFormat << std::endl;
        return false;
    }

    // Validate supported bit depths
    if (header.bitsPerSample != 8 && header.bitsPerSample != 16 && 
        header.bitsPerSample != 24 && header.bitsPerSample != 32) {
        std::cerr << "Error: Unsupported bit depth: " << header.bitsPerSample << ". Supported: 8, 16, 24, 32." << std::endl;
        return false;
    }

    rate = header.sampleRate;
    
    size_t bytesPerSample = header.bitsPerSample / 8;
    size_t bytesPerFrame = bytesPerSample * header.numChannels; // Size of one time instant across all channels
    size_t totalDataBytes = header.subchunk2Size;
    
    // Calculate number of frames (time points)
    size_t numFrames = totalDataBytes / bytesPerFrame;

    data.clear();
    data.reserve(numFrames);

    std::vector<uint8_t> buffer(bytesPerFrame);

    for (size_t i = 0; i < numFrames; ++i) {
        file.read(reinterpret_cast<char*>(buffer.data()), bytesPerFrame);
        if (file.gcount() != static_cast<std::streamsize>(bytesPerFrame)) break;

        int32_t sum = 0;
        
        // Mix all channels to mono by averaging
        for (uint16_t ch = 0; ch < header.numChannels; ++ch) {
            const uint8_t* samplePtr = buffer.data() + (ch * bytesPerSample);
            int16_t val = convert_sample_to_int16(samplePtr, header.bitsPerSample);
            sum += val;
        }
        
        // Average the sum over channels
        int16_t monoVal = static_cast<int16_t>(sum / header.numChannels);
        data.push_back(monoVal);
    }

    std::cout << "Info: Loaded '" << path << "'. Converted to Mono 16-bit (" 
              << data.size() << " samples @ " << rate << " Hz)." << std::endl;
    return true;
}

// Write WAV file (mono, 16-bit) - Unchanged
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

// Task 1: Generate sine wave - Unchanged
bool make_sine(const std::string& path, double freq, double seconds, double amp, uint32_t rate) {
    size_t numSamples = static_cast<size_t>(rate * seconds);
    std::vector<int16_t> data(numSamples);
    for (size_t i = 0; i < numSamples; ++i) {
        double val = 32767.0 * amp * std::sin(2.0 * M_PI * freq * i / rate);
        data[i] = clamp_audio(static_cast<int>(std::round(val)));
    }
    return write_wav(path, data, rate);
}

// Task 2: Change volume with safe clamping - Unchanged
void change_volume(std::vector<int16_t>& data, double factor) {
    for (size_t i = 0; i < data.size(); ++i) {
        double val = data[i] * factor;
        data[i] = clamp_audio(static_cast<int>(std::round(val)));
    }
}

// Variant 1: Decimation (telephone effect) - Unchanged
std::pair<std::vector<int16_t>, uint32_t> decimate(const std::vector<int16_t>& data, uint32_t rate, int N) {
    std::vector<int16_t> new_data;
    new_data.reserve(data.size() / N);
    for (size_t i = 0; i < data.size(); i += N) {
        new_data.push_back(data[i]);
    }
    return {new_data, rate / N};
}