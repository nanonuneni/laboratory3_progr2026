#include "wav_utils.h"
#include <iostream>
#include <limits>
#include <string>

// Helper function to read double with validation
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

// Helper function to read integer with validation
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

    // ==========================================
    // PART 1: LAB REQUIREMENTS (SINE + VOLUME)
    // ==========================================
    
    std::cout << "--- Part 1: Laboratory Tasks ---" << std::endl;
    
    // Task 1: Generate sine wave
    std::cout << "\nTask 1: Generate sine wave" << std::endl;
    double freq = read_double("  -> Enter frequency (Hz) [20-20000, default 440]: ", 20.0, 20000.0, 440.0);
    double seconds = read_double("  -> Enter duration (seconds) [0.1-10, default 2.0]: ", 0.1, 10.0, 2.0);
    
    std::cout << std::endl << "Generating clean sine wave (amp = 1.0)..." << std::endl;
    if (make_sine("input.wav", freq, seconds, 1.0, rate)) {
        std::cout << "  -> Created 'input.wav' successfully." << std::endl;
    } else {
        std::cerr << "  -> Failed to create 'input.wav'." << std::endl;
        return 1;
    }

    // Task 2: Change volume
    std::cout << std::endl << "Task 2: Change volume" << std::endl;
    int volume_percent = read_int("  -> Enter volume percentage [0-200, default 100]: ", 0, 200, 100);
    double volume_factor = volume_percent / 100.0;

    std::vector<int16_t> lab_data;
    uint32_t lab_rate;
    
    if (read_wav("input.wav", lab_data, lab_rate)) {
        change_volume(lab_data, volume_factor);
        std::cout << "  -> Volume set to " << volume_percent << "%." << std::endl;
        
        std::string output_vol_name = "output_volume_" + std::to_string(volume_percent) + ".wav";
        if (write_wav(output_vol_name, lab_data, lab_rate)) {
            std::cout << "  -> Saved '" << output_vol_name << "'" << std::endl;
        }
    } else {
        std::cerr << "  -> Failed to process volume task." << std::endl;
    }


    // ==========================================
    // PART 2: EXTERNAL FILE TEST (TELEPHONE EFFECT ONLY)
    // ==========================================
    
    std::cout << std::endl << "--- Part 2: External File Test ---" << std::endl;
    std::cout << "Testing Telephone Effect on an external WAV file." << std::endl;
    
    // Clear buffer before getline
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string source_file_path = "";
    bool file_found = false;
    
    while (!file_found) {
        std::cout << "\nEnter full path to WAV file (or type 'skip' to exit):" << std::endl;
        std::cout << "(e.g., C:/Users/User/Downloads/tu-tu-tu-du-max-verstappen.wav)" << std::endl;
        std::getline(std::cin, source_file_path); 
        
        if (source_file_path == "skip") {
            std::cout << "Skipping external test." << std::endl;
            break;
        }

        // Remove quotes if present
        if (!source_file_path.empty() && source_file_path.front() == '"' && source_file_path.back() == '"') {
             source_file_path = source_file_path.substr(1, source_file_path.length()-2);
        }

        if (source_file_path.empty()) {
            std::cout << "Path cannot be empty." << std::endl;
            continue;
        }
        
        // We don't check existence here with filesystem. 
        // We just try to read it in the next step. If it fails, read_wav will tell us.
        file_found = true; 
    }

    if (source_file_path != "" && source_file_path != "skip") {
        std::cout << "Loading file: " << source_file_path << std::endl;
        
        std::vector<int16_t> ext_data;
        uint32_t ext_rate;
        
        // read_wav will handle the "file not found" error internally
        if (read_wav(source_file_path, ext_data, ext_rate)) {
            
            std::cout << std::endl << "Applying Telephone Effect (Decimation)..." << std::endl;
            int N = read_int("  -> Enter decimation factor N [2-16, default 4]: ", 2, 16, 4);
            
            auto [decimated_data, new_rate] = decimate(ext_data, ext_rate, N);
            
            std::cout << "  -> Original Rate: " << ext_rate << " Hz" << std::endl;
            std::cout << "  -> New Rate:      " << new_rate << " Hz" << std::endl;
            std::cout << "  -> Nyquist Limit: " << (new_rate / 2) << " Hz" << std::endl;

            // Simple way to get filename without extension (manual parsing)
            // Or just save as output_external_telephone.wav to be safe
            std::string output_tel_name = "output_external_telephone_N" + std::to_string(N) + ".wav";
            
            if (write_wav(output_tel_name, decimated_data, new_rate)) {
                std::cout << "  -> SUCCESS: Saved '" << output_tel_name << "'" << std::endl;
            } else {
                std::cerr << "  -> FAILED to save output file." << std::endl;
            }
        } else {
            std::cerr << "Failed to read audio data. Check if path is correct and file is WAV." << std::endl;
        }
    }

    std::cout << std::endl << "=== All tasks completed ===" << std::endl;
    return 0;
}