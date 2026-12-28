#ifndef DIRECTORY_WATCHER_HPP
#define DIRECTORY_WATCHER_HPP

#include <optional>
#include <sys/inotify.h>
#include <unordered_map>
#include <string>

namespace HandsOn {
    std::optional<struct pollfd> initialize_inotify(const char* path, int& wd);
    bool detect_peripherial_changes(struct pollfd& pfd);
    std::unordered_map<std::string, bool> filter_js_events(struct pollfd& pfd); 
    void shutdown_inotify(struct pollfd& pfd, int wd);
}

#endif // DIRECTORY_WATCHER_HPP
