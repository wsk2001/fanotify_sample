#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/fanotify.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>

#include "json.hpp"

using json = nlohmann::json;

// PID를 통해 프로세스의 실행 파일 경로를 가져오는 함수
std::string get_process_path(pid_t pid) {
    char path_buf[PATH_MAX];
    std::string proc_path = "/proc/" + std::to_string(pid) + "/exe";
    ssize_t len = readlink(proc_path.c_str(), path_buf, sizeof(path_buf) - 1);
    if (len != -1) {
        path_buf[len] = '\0';
        return std::string(path_buf);
    }
    return "";
}

int main() {
    // 1. 설정 파일 읽기
    std::ifstream config_file("config.json");
    if (!config_file.is_open()) {
        std::cerr << "Error: Could not open config.json" << std::endl;
        return 1;
    }

    json config;
    try {
        config_file >> config;
    } catch (json::parse_error& e) {
        std::cerr << "Error: Could not parse config.json: " << e.what() << std::endl;
        return 1;
    }

    std::string mount_point = config["mount_point"];
    std::vector<std::string> blacklist = config["blacklist"].get<std::vector<std::string>>();

    // 2. fanotify 초기화
    int fan_fd = fanotify_init(FAN_CLASS_CONTENT | FAN_CLOEXEC, O_RDONLY | O_CLOEXEC);
    if (fan_fd == -1) {
        perror("fanotify_init");
        return 1;
    }

    // 3. 감시할 마운트 지점 추가
    if (fanotify_mark(fan_fd, FAN_MARK_ADD | FAN_MARK_MOUNT, FAN_OPEN_PERM, AT_FDCWD, mount_point.c_str()) == -1) {
        perror("fanotify_mark");
        close(fan_fd);
        return 1;
    }

    std::cout << "Watching mount point: " << mount_point << std::endl;
    std::cout << "Blacklisted processes:" << std::endl;
    for(const auto& process : blacklist) {
        std::cout << "- " << process << std::endl;
    }

    // 4. 이벤트 처리 루프
    char buf[4096];
    ssize_t len;
    while ((len = read(fan_fd, buf, sizeof(buf))) > 0) {
        struct fanotify_event_metadata *metadata;
        metadata = (struct fanotify_event_metadata *)buf;

        while (FAN_EVENT_OK(metadata, len)) {
            if (metadata->vers != FANOTIFY_METADATA_VERSION) {
                std::cerr << "Mismatch of fanotify metadata version." << std::endl;
                return -1;
            }

            if (metadata->fd >= 0) {
                struct fanotify_response response;
                response.fd = metadata->fd;

                std::string process_path = get_process_path(metadata->pid);
                bool is_blacklisted = false;
                if (!process_path.empty()) {
                    for (const auto& blocked_path : blacklist) {
                        if (process_path == blocked_path) {
                            is_blacklisted = true;
                            break;
                        }
                    }
                }

                if (is_blacklisted) {
                    std::cout << "DENY access for " << process_path << " (PID: " << metadata->pid << ")" << std::endl;
                    response.response = FAN_DENY;
                } else {
                    response.response = FAN_ALLOW;
                }

                write(fan_fd, &response, sizeof(response));
                close(metadata->fd);
            }

            metadata = FAN_EVENT_NEXT(metadata, len);
        }
    }

    if (len == -1) {
        perror("read");
    }

    close(fan_fd);
    return 0;
}
