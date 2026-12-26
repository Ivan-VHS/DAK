#include "mora/session.hpp"

#include <iostream>
#include <string>

int main(int argc, char** argv)
{
    const bool self_test = argc > 1 && std::string(argv[1]) == "--self-test";
    duck::mora::Session session;
    std::uint64_t desktop_id = 0;
    std::uint64_t settings_id = 0;

    if (session.create_window("Mora Desktop", {0, 0, 1280, 800}, 0, desktop_id) != duck::mora::Status::ok ||
        session.create_window("Settings", {64, 64, 720, 520}, 0, settings_id) != duck::mora::Status::ok ||
        session.focus_window(settings_id) != duck::mora::Status::ok) {
        std::cerr << "Mora session initialization failed\n";
        return 1;
    }
    if (self_test) {
        if (session.switch_workspace(1) != duck::mora::Status::ok ||
            session.find_window(desktop_id) == nullptr ||
            session.find_window(desktop_id)->visible) return 2;
        if (session.switch_workspace(0) != duck::mora::Status::ok ||
            !session.find_window(desktop_id)->visible ||
            session.focused_window() != 0) return 3;
        std::cout << "Mora native session contract: ok\n";
        return 0;
    }
    std::cout << "Mora session model ready: " << session.windows().size()
              << " windows, workspace " << session.active_workspace() << "\n";
    std::cout << "Display/input rendering is provided by the native compositor backend.\n";
    return 0;
}
