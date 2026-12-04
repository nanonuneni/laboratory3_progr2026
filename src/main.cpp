#include "wav_utils.h"
#include <iostream>
#include <limits>

double read_double(const std::string& prompt, double min_val, double max_val, double default_val) {
    double value;
    while (true) {
        std::cout << prompt;
        std::cin >> value;
        
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  -> Invalid input. Using default value: " << default_val << std::endl;
            return default_val;
        }
        
        if (value < min_val || value > max_val) {
            std::cout << "  -> Value must be between " << min_val << " and " << max_val << std::endl;
            std::cout << "  -> Using default value: " << default_val << std::endl;
            return default_val;
        }
        
        return value;
    }
}

int read_int(const std::string& prompt, int min_val, int max_val, int default_val) {
    int value;
    while (true) {
        std::cout << prompt;
        std::cin >> value;
        
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "  -> Invalid input. Using default value: " << default_val << std::endl;
            return default_val;
        }
        
        if (value < min_val || value > max_val) {
            std::cout << "  -> Value must be between " << min_val << " and " << max_val << std::endl;
            std::cout << "  -> Using default value: " << default_val << std::endl;
            return default_val;
        }
        
        return value;
    }
}

int main() {
    uint32_t rate = 44100;

    std::cout << "=== WAV Audio Processing Lab ===" << std::endl;
    std::cout << std::endl;

    std::cout << "Task 1: Generate sine wave" << std::endl;
    double freq = read_double("  -> Enter frequency (Hz) [20-20000]: ", 20.0, 20000.0, 440.0);
    double seconds = read_double("  -> Enter duration (seconds) [0.1-10]: ", 0.1, 10.0, 2.0);
    
    std::cout << std::endl << "Generating clean sine wave (amp = 1.0)..." << std::endl;
    if (make_sine("input.wav", freq, seconds, 1.0, rate)) {
        std::cout << "  -> Created 'input.wav' successfully." << std::endl;
        std::cout << "     Frequency: " << freq << " Hz, Duration: " << seconds << " s" << std::endl;
    } else {
        std::cerr << "  -> Failed to create 'input.wav'." << std::endl;
    }

    std::cout << std::endl << "Generating clipped sine wave (amp = 2.0)..." << std::endl;
    if (make_sine("input_clipped.wav", freq, seconds, 2.0, rate)) {
        std::cout << "  -> Created 'input_clipped.wav' successfully." << std::endl;
        std::cout << "     (Demonstrates clipping effect)" << std::endl;
    } else {
        std::cerr << "  -> Failed to create 'input_clipped.wav'." << std::endl;
    }
    std::cout << std::endl;

    std::cout << "Task 2: Change volume" << std::endl;
    int volume_percent = read_int("  -> Enter volume percentage [0-200, default 100]: ", 0, 200, 100);
    double volume_factor = volume_percent / 100.0;
    
    std::vector<int16_t> data;
    uint32_t read_rate;
    
    if (read_wav("input.wav", data, read_rate)) {
        std::cout << "  -> Read 'input.wav' successfully (" << data.size() << " samples)." << std::endl;
        
        change_volume(data, volume_factor);
        std::cout << "  -> Volume set to " << volume_percent << "% (factor: " << volume_factor << ")." << std::endl;
        
        std::string output_filename = "output_volume_" + std::to_string(volume_percent) + ".wav";
        if (write_wav(output_filename, data, read_rate)) {
            std::cout << "  -> Created '" << output_filename << "' successfully." << std::endl;
        } else {
            std::cerr << "  -> Failed to create output file." << std::endl;
        }
    } else {
        std::cerr << "  -> Failed to read 'input.wav'." << std::endl;
    }
    std::cout << std::endl;

    std::cout << "Variant 1: Decimation (telephone effect)" << std::endl;
    int N = read_int("  -> Enter decimation factor N [2-16]: ", 2, 16, 4);
    
    if (read_wav("input.wav", data, read_rate)) {
        std::cout << "  -> Decimation factor: " << N << std::endl;
        std::cout << "  -> Original sample rate: " << read_rate << " Hz" << std::endl;
        
        auto [new_data, new_rate] = decimate(data, read_rate, N);
        std::cout << "  -> New sample rate: " << new_rate << " Hz" << std::endl;
        std::cout << "  -> New sample count: " << new_data.size() << std::endl;
        std::cout << "  -> Nyquist frequency: " << (new_rate / 2) << " Hz" << std::endl;
        
        std::string output_filename = "output_telephone_N" + std::to_string(N) + ".wav";
        if (write_wav(output_filename, new_data, new_rate)) {
            std::cout << "  -> Created '" << output_filename << "' successfully." << std::endl;
        } else {
            std::cerr << "  -> Failed to create output file." << std::endl;
        }
    } else {
        std::cerr << "  -> Failed to read 'input.wav' for decimation." << std::endl;
    }
    std::cout << std::endl;

    std::cout << "=== All tasks completed ===" << std::endl;
    std::cout << "Generated files:" << std::endl;
    std::cout << "  - input.wav (original sine wave)" << std::endl;
    std::cout << "  - input_clipped.wav (clipped sine wave)" << std::endl;
    std::cout << "  - output_volume_" << volume_percent << ".wav (volume adjusted)" << std::endl;
    std::cout << "  - output_telephone_N" << N << ".wav (decimated, telephone effect)" << std::endl;

    return 0;
}