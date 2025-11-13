/* Copyright (c) ghgltggamer 2025
 * Written by ghgltggamer
 * Licensed under the MIT License
 * Please refer the documentation / README.md for more information
 * Goblin's Demonic Tiny Web Server - GDTWS is a free and open source program written with the help of cpp-httplib by Yuji Hirose, But the one which is maintained by the GDTWS Project not the official one, So any bugs related to the webserver are intended to go to the issues of GDTWS.
 * Feel free to write your own backend on top of this or modify this as your wish
 */


#include "../include/httplib/httplib.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace std;

static string read_file(const string& path) {
    ifstream f(path, ios::binary); // binary mode keeps UTF-8 intact
    if (!f.is_open()) return {};
    return string((istreambuf_iterator<char>(f)), {});
}

static string mime_type(const string& ext) {
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".css")  return "text/css; charset=utf-8";
    if (ext == ".js")   return "application/javascript; charset=utf-8";
    if (ext == ".png")  return "image/png";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".gif")  return "image/gif";
    if (ext == ".svg")  return "image/svg+xml; charset=utf-8";
    return "text/plain; charset=utf-8";
}

int main(int argc, char* argv[]) {
    srand(static_cast<unsigned>(time(nullptr)));

    // --- CLI argument parsing ---
    int port = 8080;
    string root_dir = ".";
    const string version_string = "Goblin's Demonic Tiny Web Server v0.1.0 🧙‍♂️";

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--version" || arg == "-v") {
            cout << version_string << '\n';
            return 0;
        } else if ((arg == "--port" || arg == "-p") && i + 1 < argc) {
            port = stoi(argv[++i]);
        } else if ((arg == "--root" || arg == "-r") && i + 1 < argc) {
            root_dir = argv[++i];
        } else {
            cerr << "Unknown option: " << arg << '\n';
            cerr << "Usage: " << argv[0] << " [--port <n>] [--root <dir>] [--version]\n";
            return 1;
        }
    }

    // --- Funny error messages ---
    vector<string> funny_404s = {
        "💀 <b>Ahh... this file fell asleep with 404.</b>",
        "🕵️‍♂️ <b>File not found. Maybe it went undercover?</b>",
        "🚀 <b>404: This page blasted off to another galaxy.</b>",
        "👻 <b>You’re trying to reach a ghost (404).</b>",
        "🔥 <b>This file burned in C++ undefined behavior.</b>",
        "⚙️ <b>std::nullopt — nothing here but void.</b>",
        "💣 <b>Segmentation fault (core dumped) – 404 edition.</b>"
    };

    httplib::Server svr;
    if (!svr.is_valid()) {
        cerr << "[❌ ERROR] Unable to start the server, please try again.\n";
        return 1;
    }

    // Load index.html from root
    string index_path = root_dir + "/index.html";
    string data = read_file(index_path);
    if (data.empty())
        data = "<h2>Server Console &gt; FAILED LOADING (index.html)</h2><p>Nothing to render here.</p>";

    // --- Pre-routing handler ---
    svr.set_pre_routing_handler([&](const httplib::Request& req, httplib::Response& res) {
        using namespace std::filesystem;

        if (req.path == "/")
            return httplib::Server::HandlerResponse::Unhandled;

        // Combine root dir + requested path safely
        path safe_path = weakly_canonical(path(root_dir) / req.path.substr(1));
        if (safe_path.string().find(weakly_canonical(root_dir).string()) != 0) {
            // Prevent path traversal attacks
            res.status = 403;
            // res.set_content("<h1>🚫 Access Denied</h1><p>Nice try, hacker.</p>", "text/html; charset=utf-8");
            res.set_content("<h1>🚫 Access Denied</h1><p>Path Manipulation isn't allowed. (i.e: using `//` , `/../` isn't allowed in the url due to security reasons. Please contact this server's maintainers if you believes that this was a bug)</p>", "text/html; charset=utf-8");
            cout << "🚫 Attempted access outside root: " << req.path << '\n';
            return httplib::Server::HandlerResponse::Handled;
        }

        cout << "📨 Requested: " << req.path << '\n';

        if (is_directory(safe_path))
            safe_path /= "index.html";

        string contents = read_file(safe_path.string());
        if (contents.empty()) {
            string msg = funny_404s[rand() % funny_404s.size()];

            // Show only the relative path, not machine path
            string display_path = req.path.empty() ? "/" : req.path;

            string html = "<html><body style='font-family:monospace;text-align:center;padding:40px;'>"
                          "<h1 style='color:red;'>404 Not Found</h1>"
                          "<p>" + msg + "</p>"
                          "<p><small>Requested: " + display_path + "</small></p>"
                          "</body></html>";
            res.status = 404;
            res.set_content(html, "text/html; charset=utf-8");
            cout << "⚠️  " << msg << " (" << display_path << ")\n";
            return httplib::Server::HandlerResponse::Handled;
        }

        string ext = safe_path.extension().string();
        res.set_content(contents, mime_type(ext));
        cout << "✅ Served " << req.path << " as " << mime_type(ext) << '\n';
        return httplib::Server::HandlerResponse::Handled;
    });

    // --- Root route ---
    svr.Get("/", [&data](const httplib::Request&, httplib::Response& res) {
        res.set_content(data, "text/html; charset=utf-8");
        cout << "🏠 Served index.html\n";
    });

    cout << "🚀 " << version_string << '\n';
    cout << "📂 Root directory: " << filesystem::absolute(root_dir) << '\n';
    cout << "🌐 Server started on: http://0.0.0.0:" << port << "\n";
    svr.listen("0.0.0.0", port);
}
