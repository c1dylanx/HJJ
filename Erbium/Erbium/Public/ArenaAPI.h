#pragma once

// ============================================================
//  ArenaAPI — reporte les events d'arène (kill / mort / victoire)
//  du GS Erbium vers le backend.
//
//      POST http://<BACKEND_HOST>:<BACKEND_PORT>/arena/api/gs/event
//      Body JSON: { "username": "...", "type": "kill|death|win",
//                   "killedByPlayer": true/false, "fallDeath": true/false }
//
//  Le backend résout username -> accountId et applique le barème de
//  la division du joueur. Les requêtes partent sur un thread détaché :
//  elles ne bloquent JAMAIS le game thread.
// ============================================================

#include <thread>
#include <string>

namespace ArenaAPI
{
    // --- Configuration (à adapter si besoin) -------------------
    static constexpr const char* BACKEND_HOST = "127.0.0.1";
    static constexpr int         BACKEND_PORT = 3551; // port HTTP principal du backend
    // -----------------------------------------------------------

    // Échappe les guillemets/backslash pour insérer un nom dans du JSON.
    inline std::string JsonEscape(const std::string& in)
    {
        std::string out;
        out.reserve(in.size() + 8);
        for (char c : in)
        {
            if (c == '"' || c == '\\') { out.push_back('\\'); out.push_back(c); }
            else if (c == '\n' || c == '\r' || c == '\t') { out.push_back(' '); }
            else out.push_back(c);
        }
        return out;
    }

    inline void PostEvent(const std::string& username, const char* type, bool killedByPlayer, bool fallDeath)
    {
        if (username.empty())
            return;

        std::string safeName = JsonEscape(username);
        std::string body = std::string("{\"username\":\"") + safeName + "\",\"type\":\"" + type
            + "\",\"killedByPlayer\":" + (killedByPlayer ? "true" : "false")
            + ",\"fallDeath\":" + (fallDeath ? "true" : "false") + "}";

        char url[128];
        sprintf_s(url, "http://%s:%d/arena/api/gs/event", BACKEND_HOST, BACKEND_PORT);
        std::string urlStr = url;

        printf("[Arena] %s -> %s\n", type, body.c_str());

        std::thread([urlStr, body]()
        {
            CURL* curl = curl_easy_init();
            if (!curl)
                return;

            curl_slist* headers = curl_slist_append(NULL, "Content-Type: application/json");

            curl_easy_setopt(curl, CURLOPT_URL, urlStr.c_str());
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
            curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 3L);

            curl_easy_perform(curl);

            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
        }).detach();
    }

    inline void ReportKill(const std::string& killerName)  { PostEvent(killerName, "kill", true, false); }
    inline void ReportWin(const std::string& winnerName)   { PostEvent(winnerName, "win", false, false); }
    inline void ReportDeath(const std::string& victimName, bool byPlayer, bool fall)
    {
        PostEvent(victimName, "death", byPlayer, fall);
    }
}
