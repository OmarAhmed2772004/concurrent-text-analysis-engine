#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <memory>
#include <thread>
#include <filesystem>
#include <cctype>
#include <algorithm>

namespace fs = std::filesystem;

// ============================================================================
// 1. DESIGN PATTERN: STRATEGY PATTERN (For Modular Text Analysis Metrics)
// ============================================================================
class IAnalysisStrategy {
public:
    virtual ~IAnalysisStrategy() = default;
    virtual std::string get_metric_name() const = 0;
    virtual void analyze(const std::string& text, 
                         std::unordered_map<std::string, double>& global_results, 
                         std::mutex& mtx) = 0;
};

// Strategy 1: Word Frequency Counter
class WordFrequencyStrategy : public IAnalysisStrategy {
public:
    std::string get_metric_name() const override { return "Total Unique Words"; }

    void analyze(const std::string& text, 
                 std::unordered_map<std::string, double>& global_results, 
                 std::mutex& mtx) override {
        std::unordered_map<std::string, size_t> local_counts;
        std::string current_word = "";

        for (char ch : text) {
            if (std::isalnum(static_cast<unsigned char>(ch))) {
                current_word += std::tolower(static_cast<unsigned char>(ch));
            } else if (!current_word.empty()) {
                local_counts[current_word]++;
                current_word.clear();
            }
        }
        if (!current_word.empty()) local_counts[current_word]++;

        // Critical Section: Thread-safe merge into the shared results
        std::lock_guard<std::mutex> lock(mtx);
        global_results["Unique Words Count"] += local_counts.size();
    }
};

// Strategy 2: Text Complexity & Readability (Basic Metric Calculation)
class TextComplexityStrategy : public IAnalysisStrategy {
public:
    std::string get_metric_name() const override { return "Text Complexity Assessment"; }

    void analyze(const std::string& text, 
                 std::unordered_map<std::string, double>& global_results, 
                 std::mutex& mtx) override {
        size_t sentences = 0;
        size_t words = 0;

        bool in_word = false;
        for (char ch : text) {
            if (std::isalnum(static_cast<unsigned char>(ch))) {
                if (!in_word) {
                    words++;
                    in_word = true;
                }
            } else {
                in_word = false;
                if (ch == '.' || ch == '!' || ch == '?') {
                    sentences++;
                }
            }
        }
        if (sentences == 0) sentences = 1; // Prevent division by zero

        double avg_sentence_length = static_cast<double>(words) / sentences;

        std::lock_guard<std::mutex> lock(mtx);
        global_results["Total Estimated Words Found"] += words;
        global_results["Total Sentences Found"] += sentences;
        global_results["Average Sentence Length (Words per Sentence)"] = avg_sentence_length;
    }
};

// ============================================================================
// 2. DESIGN PATTERN: FACTORY METHOD PATTERN (For Safe File Content Extraction)
// ============================================================================
class IFileReader {
public:
    virtual ~IFileReader() = default;
    virtual std::string read_all(const fs::path& filepath) = 0;
};

class PlainTextReader : public IFileReader {
public:
    std::string read_all(const fs::path& filepath) override {
        std::ifstream file(filepath, std::ios::in | std::ios::binary);
        if (!file) return "";
        std::ostringstream sstr;
        sstr << file.rdbuf();
        return sstr.str();
    }
};

class FileIngestFactory {
public:
    static std::unique_ptr<IFileReader> create_reader(const fs::path& filepath) {
        if (filepath.extension() == ".txt" || filepath.extension() == ".csv") {
            return std::make_unique<PlainTextReader>();
        }
        return nullptr; // Unsupported format handler
    }
};

// ============================================================================
// 3. MAIN CONCURRENT ENGINE ARCHITECTURE
// ============================================================================
class TextAnalysisEngine {
private:
    std::vector<std::unique_ptr<IAnalysisStrategy>> strategies;
    std::unordered_map<std::string, double> aggregated_metrics;
    std::mutex engine_mutex;

public:
    void register_strategy(std::unique_ptr<IAnalysisStrategy> strat) {
        strategies.push_back(std::move(strat));
    }

    void process_directory_parallel(const std::string& directory_path) {
        fs::path target_dir(directory_path);
        if (!fs::exists(target_dir) || !fs::is_directory(target_dir)) {
            std::cerr << "[Error] Provided path is missing or invalid: " << directory_path << "\n";
            return;
        }

        std::vector<std::thread> thread_pool;

        std::cout << "[System] Initializing file ingestion scanning via std::filesystem...\n";
        for (const auto& entry : fs::directory_iterator(target_dir)) {
            if (entry.is_regular_file()) {
                fs::path file_path = entry.path();
                
                // Multithreaded deployment worker via modern Lambda wrappers
                thread_pool.emplace_back([this, file_path]() {
                    auto reader = FileIngestFactory::create_reader(file_path);
                    if (!reader) return;

                    std::string content = reader->read_all(file_path);
                    if (content.empty()) return;

                    // Execute all applied analysis algorithms concurrently
                    for (auto& strategy : strategies) {
                        strategy->analyze(content, aggregated_metrics, engine_mutex);
                    }
                });
            }
        }

        // Standard thread synchronization block to prevent application thread leaking
        for (auto& worker : thread_pool) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    void print_formatted_report() const {
        std::cout << "\n==================================================\n";
        std::cout << "        ADVANCED TEXT METRICS CAPSTONE REPORT     \n";
        std::cout << "==================================================\n";
        if (aggregated_metrics.empty()) {
            std::cout << "[Warning] No valid text data parsed or processed.\n";
            return;
        }
        for (const auto& [metric_name, value] : aggregated_metrics) {
            std::cout << " -> " << metric_name << ": " << value << "\n";
        }
        std::cout << "==================================================\n";
    }
};

// ============================================================================
// 4. AUTOMATED EXECUTION SIMULATION PIPELINE
// ============================================================================
int main() {
    std::string sandbox_dir = "./text_sandbox";
    
    // Creating sandbox environment automatically for immediate verification
    fs::create_directory(sandbox_dir);
    
    std::ofstream file1(sandbox_dir + "/sample_1.txt");
    file1 << "Design patterns are incredibly useful tools for C++ software architecture. "
          << "This system processes strings multi-threaded.";
    file1.close();

    std::ofstream file2(sandbox_dir + "/sample_2.txt");
    file2 << "Concurrency boosts data throughput bottlenecks significantly! "
          << "Advanced C++ brings direct efficiency benefits down to systems code architecture hierarchies.";
    file2.close();

    std::cout << "[Initialization] Temporary data files deployed successfully inside: " << sandbox_dir << "\n";

    // Build processing instance setup
    TextAnalysisEngine analysis_system;
    
    // Injecting strategies inside the environment layout
    analysis_system.register_strategy(std::make_unique<WordFrequencyStrategy>());
    analysis_system.register_strategy(std::make_unique<TextComplexityStrategy>());

    // Fire application engine parallel loops
    std::cout << "[Processing] Booting concurrent analysis engine pipelines...\n";
    analysis_system.process_directory_parallel(sandbox_dir);

    // Fetch analytical output visualizations
    analysis_system.print_formatted_report();

    // Clean up directory artifacts automatically from development machine environment
    fs::remove_all(sandbox_dir);
    std::cout << "[Cleanup] Evaluation workspace cleared down smoothly.\n";

    return 0;
}