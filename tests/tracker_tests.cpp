#include "tracker.hpp"
#include "jsonl_storage.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace partytracker;

int main() {
    Tracker tracker;
    assert(tracker.addPlayer("p1", "Player One"));
    assert(tracker.addPlayer("p2", "Player Two"));
    assert(!tracker.addPlayer("p1", "Duplicate"));
    assert(tracker.selectedPlayerId() == std::optional<std::string>("p1"));

    Attempt a;
    a.attemptId = "a1"; a.playerName = "Player One";
    a.songKey = "custom_level_abc"; a.songName = "Test Song";
    a.startedAtUtc = "2026-12-21T10:00:00Z";
    assert(tracker.beginAttempt(a));
    assert(tracker.countAttempts("p1", "custom_level_abc") == 1);
    assert(tracker.finishAttempt("a1", AttemptStatus::Completed,
                                 "2026-12-21T10:03:00Z", 123456, 0.982, 812, "SS", true));
    assert(!tracker.finishAttempt("a1", AttemptStatus::Failed));

    assert(tracker.selectPlayer("p2"));
    Attempt b;
    b.attemptId = "a2"; b.songKey = "custom_level_abc";
    b.songName = "Test Song"; b.startedAtUtc = "2026-12-21T10:05:00Z";
    assert(tracker.beginAttempt(b));
    assert(tracker.finishAttempt("a2", AttemptStatus::Failed));
    assert(tracker.songStats("p2", "custom_level_abc").failed == 1);
    assert(tracker.songStats("p1", "custom_level_abc").completed == 1);

    Attempt c;
    c.attemptId = "a3"; c.songKey = "other_song"; c.songName = "Crash test";
    c.startedAtUtc = "2026-12-21T10:10:00Z";
    assert(tracker.beginAttempt(c));
    assert(tracker.recoverOpenAttempts("2026-12-21T10:11:00Z") == 1);
    assert(tracker.songStats("p2", "other_song").interrupted == 1);
    assert(tracker.recoverOpenAttempts("2026-12-21T10:12:00Z") == 0);

    const auto jsonl = tracker.toJsonLines();
    assert(jsonl.find("\"status\":\"completed\"") != std::string::npos);
    assert(jsonl.find("\"status\":\"failed\"") != std::string::npos);
    assert(jsonl.find("\"status\":\"interrupted\"") != std::string::npos);
    assert(jsonl.find("\"fullCombo\":true") != std::string::npos);

    const std::string path = "tracker-test.jsonl";
    std::remove(path.c_str());
    JsonlStorage storage(path);
    assert(storage.saveSnapshot(jsonl));
    std::ifstream in(path, std::ios::binary);
    const std::string saved((std::istreambuf_iterator<char>(in)), {});
    assert(saved == jsonl);

    std::string loaded;
    assert(storage.loadSnapshot(loaded));
    assert(loaded == jsonl);
    std::remove(path.c_str());

    std::cout << "All tracker core tests passed\n";
}
