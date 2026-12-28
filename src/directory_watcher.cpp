#include <err.h>
#include <filesystem>
#include <iostream>
#include <sys/inotify.h>
#include <unistd.h>
#include <poll.h>

#include "../include/directory_watcher.hpp"

#define EVENT_SIZE ( sizeof (struct inotify_event) )
#define EVENT_BUF_LEN ( 1024 * ( EVENT_SIZE + 16 ) )

/*
 * TODO: Make some vars static or put this in a class to avoid recreating 
 * fd and wd each scan. A thread would be nice to avoid scanning too often
 */

namespace HandsOn {
    std::optional<struct pollfd> initialize_inotify(const char* path, int& wd) {
        struct pollfd pfd{};

        if (!std::filesystem::exists(path) || !std::filesystem::is_directory(path)) {
            std::cerr << "The " << path << " directory isn't accessible or doesn't exist." << std::endl;
            return std::nullopt;
        }

        if ((pfd.fd = inotify_init1(IN_NONBLOCK)) < 0) {
            perror("inotify_init:");
            return std::nullopt;
        }

        if ((wd = inotify_add_watch(pfd.fd, path, IN_CREATE | IN_DELETE)) < 0) {
            perror("inotify_add_watch:");
            close(pfd.fd);
            return std::nullopt;
        }

        pfd.events = POLLIN;

        return pfd;
    };

    bool detect_peripherial_changes(struct pollfd& pfd) {
        int ready;

        if ((ready = poll(&pfd, 1, 0)) == -1) {
            return false;
        }

        return true;
    }

    std::unordered_map<std::string, bool> filter_js_events(struct pollfd& pfd) {
        std::unordered_map<std::string, bool> joystick_names;
        char buffer[EVENT_BUF_LEN];

        int length = read(pfd.fd, buffer, EVENT_BUF_LEN);
        if (length < 0) {
            if (!(errno == EAGAIN) || !(errno == EWOULDBLOCK))
                perror("event reading:");
            return joystick_names;
        }

        int i = 0;
        while (i < length) {
            struct inotify_event *event = (struct inotify_event *) &buffer[i];

            if (event->len) {
                std::string name = event->name;
                if (event->mask & IN_CREATE) {
                    if (name.rfind("js", 0) == 0) {
                        joystick_names[event->name] = true;
                        std::cout << "Filtered added: " << name << std::endl;
                    }
                } else if (event->mask & IN_DELETE) {
                    if (name.rfind("js", 0) == 0) {
                        joystick_names[event->name] = false;
                        std::cout << "Filtered removed: " << name << std::endl;
                    }
                }
            }

            i += EVENT_SIZE + event->len;
        }

        return joystick_names;
    }

    void shutdown_inotify(struct pollfd& pfd, int wd) {
        inotify_rm_watch(pfd.fd, wd);

        close(pfd.fd);
    }
}
