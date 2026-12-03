#pragma once
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include "core/assets.hpp"
#include "audio/playlist.hpp"

enum class CollectionGrouping : uint8_t {
    ByFolder,    // Each subfolder under root becomes a named collection (e.g. "forestjump", "spacewalk")
    ByExtension  // Groups all discovered files by format (e.g. "ogg", "wav", "mp3")
};

struct AudioCollection {
    std::string name;
    std::vector<std::string> track_paths;
    std::vector<std::string> track_titles; // Clean stems for UI display
};

struct AudioCollectionBank {
    // Configurable attributes
    std::string base_rel_path = "audio/collections";
    CollectionGrouping grouping = CollectionGrouping::ByFolder;
    std::vector<std::string> allowed_extensions = { ".ogg", ".wav", ".flac", ".opus", ".mp3" }; // Empty = "auto"

    std::vector<AudioCollection> collections;
    std::unordered_map<std::string, size_t> name_to_index;
    size_t active_collection_idx = 0;

    void set_filter_auto() {
        allowed_extensions = { ".ogg", ".wav", ".flac", ".opus", ".mp3" };
    }

    void set_filter_types(std::vector<std::string> exts) {
        for (auto& e : exts) {
            if (!e.empty() && e[0] != '.') e.insert(e.begin(), '.');
            std::transform(e.begin(), e.end(), e.begin(), ::tolower);
        }
        allowed_extensions = std::move(exts);
    }

    bool is_allowed_file(const std::filesystem::path& p) const {
        if (allowed_extensions.empty()) return true;
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        return std::find(allowed_extensions.begin(), allowed_extensions.end(), ext) != allowed_extensions.end();
    }

    // Scans base_rel_path and populates collections automatically
    void scan(const AssetManager& assets) {
        collections.clear();
        name_to_index.clear();
        active_collection_idx = 0;

        std::filesystem::path scan_root = assets.root_dir / base_rel_path;
        std::error_code ec;
        if (!std::filesystem::exists(scan_root, ec)) return;

        auto add_track_to_bucket = [&](const std::string& bucket_name, const std::filesystem::path& file_path) {
            size_t idx = 0;
            if (auto it = name_to_index.find(bucket_name); it != name_to_index.end()) {
                idx = it->second;
            } else {
                idx = collections.size();
                name_to_index[bucket_name] = idx;
                collections.push_back(AudioCollection{ .name = bucket_name });
            }
            collections[idx].track_paths.push_back(file_path.string());
            collections[idx].track_titles.push_back(file_path.stem().string());
        };

        if (grouping == CollectionGrouping::ByFolder) {
            // 1. Direct files inside scan_root go into "default"
            for (const auto& entry : std::filesystem::directory_iterator(scan_root, ec)) {
                if (entry.is_regular_file() && is_allowed_file(entry.path())) {
                    add_track_to_bucket("default", entry.path());
                } else if (entry.is_directory()) {
                    std::string folder_name = entry.path().filename().string();
                    for (const auto& sub : std::filesystem::directory_iterator(entry.path(), ec)) {
                        if (sub.is_regular_file() && is_allowed_file(sub.path())) {
                            add_track_to_bucket(folder_name, sub.path());
                        }
                    }
                }
            }
        } else {
            // Group recursively by file extension ("ogg", "wav", "mp3")
            for (const auto& entry : std::filesystem::recursive_directory_iterator(scan_root, ec)) {
                if (entry.is_regular_file() && is_allowed_file(entry.path())) {
                    std::string ext_name = entry.path().extension().string();
                    if (!ext_name.empty() && ext_name[0] == '.') ext_name.erase(0, 1);
                    std::transform(ext_name.begin(), ext_name.end(), ext_name.begin(), ::tolower);
                    add_track_to_bucket(ext_name, entry.path());
                }
            }
        }

        // Sort tracks alphabetically inside each collection
        for (auto& col : collections) {
            std::vector<size_t> order(col.track_paths.size());
            for (size_t i = 0; i < order.size(); ++i) order[i] = i;
            std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return col.track_titles[a] < col.track_titles[b]; });

            std::vector<std::string> sorted_paths, sorted_titles;
            sorted_paths.reserve(order.size());
            sorted_titles.reserve(order.size());
            for (size_t idx : order) {
                sorted_paths.push_back(std::move(col.track_paths[idx]));
                sorted_titles.push_back(std::move(col.track_titles[idx]));
            }
            col.track_paths = std::move(sorted_paths);
            col.track_titles = std::move(sorted_titles);
        }
    }

    // Loads a named collection (e.g. "forestjump") directly into PlaylistEngine
    bool activate(std::string_view collection_name, PlaylistEngine& playlist, bool auto_play = true) {
        auto it = name_to_index.find(std::string(collection_name));
        if (it == name_to_index.end()) return false;
        return activate_index(it->second, playlist, auto_play);
    }

    bool activate_index(size_t index, PlaylistEngine& playlist, bool auto_play = true) {
        if (index >= collections.size()) return false;
        active_collection_idx = index;
        playlist.tracks = collections[index].track_paths;
        return playlist.load_track(0, auto_play);
    }

    const AudioCollection* current() const {
        return (active_collection_idx < collections.size()) ? &collections[active_collection_idx] : nullptr;
    }
};
