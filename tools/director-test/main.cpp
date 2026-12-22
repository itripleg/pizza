// Runs PizzaDirector.cpp on a PC against a fake clock, a fake PIR and a fake player,
// and checks what it orders. No Mega, no Bottango.
//
// Build from this folder with any C++17 compiler, for example a portable zig:
//   zig c++ -std=c++17 -I . -I ../../BottangoArduinoDriver
//       main.cpp ../../BottangoArduinoDriver/PizzaDirector.cpp -o director-test
// It prints the timeline of one visit, then one line per check. Exit code 0 means all passed.
#include "Arduino.h"
#include "PizzaDirector.h"
#include <functional>
#include <string>
#include <vector>

unsigned long millis() { return 0; }
unsigned long micros() { return 0; }
int digitalRead(int) { return 0; }

using namespace PizzaDirector;

struct Event
{
    unsigned long atMs; // since the start of the run
    Order::Kind kind;
    int index;
    bool loop;
    bool cutShort;        // a one-shot animation was still playing when this was ordered
    long sincePrevEndMs;  // time since the previous one-shot animation finished, -1 if none
};

struct Run
{
    std::vector<Event> events;
    std::vector<std::string> states; // describe() each time it changes
};

static int failures = 0;
static void check(bool ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
    {
        failures++;
    }
}

// durationMs[i]: how long animation i runs when played once
static Run simulate(const Settings &settings, const std::vector<unsigned long> &durationMs, unsigned long runMs,
                    const std::function<bool(unsigned long)> &motionAt, unsigned long clockStart = 0)
{
    Run run;
    begin(settings, (uint8_t)durationMs.size(), clockStart);

    int current = -1;
    bool looping = false;
    unsigned long endsAt = 0;   // run time
    long lastOneShotEnd = -1;   // run time
    std::string lastState;

    for (unsigned long t = 0; t <= runMs; t += 2)
    {
        if (current >= 0 && !looping && t >= endsAt)
        {
            lastOneShotEnd = (long)endsAt;
            current = -1;
        }
        bool playing = current >= 0;
        Order order = update(motionAt(t), playing, clockStart + t);
        if (order.kind != Order::NONE)
        {
            Event e;
            e.atMs = t;
            e.kind = order.kind;
            e.index = order.kind == Order::START ? order.index : -1;
            e.loop = order.loop;
            e.cutShort = playing && !looping;
            e.sincePrevEndMs = lastOneShotEnd < 0 ? -1 : (long)t - lastOneShotEnd;
            run.events.push_back(e);

            if (order.kind == Order::START && order.index < durationMs.size())
            {
                current = order.index;
                looping = order.loop;
                endsAt = t + durationMs[order.index];
            }
            else
            {
                current = -1; // STOP, or a START the player has no animation for
            }
        }
        std::string state = describe();
        if (state != lastState)
        {
            char line[64];
            sprintf(line, "%7.1f s  %s", t / 1000.0, state.c_str());
            run.states.push_back(line);
            lastState = state;
        }
    }
    return run;
}

static bool noneCutShort(const Run &run)
{
    for (const Event &e : run.events)
    {
        if (e.cutShort)
        {
            return false;
        }
    }
    return true;
}

static std::vector<int> starts(const Run &run)
{
    std::vector<int> out;
    for (const Event &e : run.events)
    {
        if (e.kind == Order::START)
        {
            out.push_back(e.index);
        }
    }
    return out;
}

int main()
{
    // the settings in PizzaConfig.h as shipped: rest 0, greeting 1, sign-off 2, the rest extras
    Settings standard = {0, 1, 2, 30000, 4000, 1000, 4000, 6, 20000, 60000};
    std::vector<unsigned long> eight = {8000, 3000, 3000, 5000, 5000, 5000, 5000, 5000};

    // ---- one visit: someone is there from 40 s to 65 s ----
    Run visit = simulate(standard, eight, 120000, [](unsigned long t) { return t >= 40000 && t < 65000; });
    printf("one visit, PIR on from 40 s to 65 s:\n");
    for (const std::string &line : visit.states)
    {
        printf("  %s\n", line.c_str());
    }
    printf("\n");
    {
        std::vector<int> s = starts(visit);
        check(s.size() >= 5 && s[0] == 0 && visit.events[0].loop && visit.events[0].atMs >= 30000 && visit.events[0].atMs < 30010,
              "warm-up over at 30 s: the rest loop starts, looping");
        check(s.size() >= 2 && s[1] == 1 && visit.events[1].atMs >= 40000 && visit.events[1].atMs < 40010, "arrival at 40 s: the greeting, at once");
        bool extrasOnly = true, distinct = true, gapsOk = true;
        for (size_t i = 2; i + 2 < s.size(); i++)
        {
            extrasOnly = extrasOnly && s[i] >= 3 && s[i] <= 7;
            for (size_t j = 2; j < i; j++)
            {
                distinct = distinct && s[i] != s[j];
            }
            long gap = visit.events[i].sincePrevEndMs;
            gapsOk = gapsOk && gap >= 1000 && gap <= 4004;
        }
        check(s.size() >= 6 && extrasOnly, "while they stay: extras, and only extras");
        check(distinct, "no extra twice in the visit (five extras to deal, at most five played)");
        check(gapsOk, "every pause between animations is 1 to 4 s");
        check(s.size() >= 2 && s[s.size() - 2] == 2 && s.back() == 0 && visit.events.back().loop, "after they go: the sign-off, then the rest loop");
        check(visit.events[visit.events.size() - 2].atMs >= 69000, "the sign-off waits out the 4 s linger after the PIR drops at 65 s");
        check(noneCutShort(visit), "nothing was cut short");
    }

    // ---- motion only while warming up ----
    {
        Run run = simulate(standard, eight, 90000, [](unsigned long t) { return t >= 5000 && t < 20000; });
        std::vector<int> s = starts(run);
        check(s.size() == 1 && s[0] == 0, "motion during the warm-up is ignored");
    }

    // ---- a PIR stuck on for ten minutes ----
    {
        Run run = simulate(standard, eight, 600000, [](unsigned long) { return true; });
        std::vector<int> s = starts(run);
        bool breathers = true, repeats = false, decks = true;
        int extrasInVisit = 0, visits = 0;
        std::vector<int> dealt;
        for (size_t i = 0; i < run.events.size(); i++)
        {
            const Event &e = run.events[i];
            if (e.index >= 3)
            {
                extrasInVisit++;
                if (!dealt.empty() && dealt.back() == e.index)
                {
                    repeats = true;
                }
                dealt.push_back(e.index);
            }
            if (e.index == 2)
            {
                breathers = breathers && extrasInVisit == 6;
                extrasInVisit = 0;
                visits++;
            }
            // a greeting that follows a sign-off must come at least the breather later
            if (e.index == 1 && i >= 2 && run.events[i - 2].index == 2)
            {
                breathers = breathers && (e.atMs - (run.events[i - 2].atMs + 3000)) >= 20000;
            }
        }
        for (size_t d = 0; d + 5 <= dealt.size(); d += 5)
        {
            int seen = 0;
            for (size_t k = d; k < d + 5; k++)
            {
                seen |= 1 << dealt[k];
            }
            decks = decks && seen == 0xF8; // extras 3..7, each once
        }
        check(visits >= 5 && breathers, "stuck PIR: sign-off after every 6 extras, then at least 20 s of rest");
        check(!repeats, "stuck PIR: never the same extra twice running");
        check(dealt.size() >= 30 && decks, "stuck PIR: every extra comes up before any comes round again");
        check(noneCutShort(run), "stuck PIR: nothing was cut short");
    }

    // ---- someone walks up during the sign-off ----
    {
        // a pause longer than the linger, so the first visit is exactly: greeting 40-43 s,
        // gone by 46 s, sign-off 46-49 s
        Settings slow = standard;
        slow.gapMinMs = 5000;
        slow.gapMaxMs = 5000;
        Run run = simulate(slow, eight, 120000, [](unsigned long t) { return (t >= 40000 && t < 42000) || (t >= 55000 && t < 57000); });
        std::vector<int> s = starts(run);
        Run during = simulate(slow, eight, 120000, [](unsigned long t) { return (t >= 40000 && t < 42000) || (t >= 47500 && t < 48500); });
        std::vector<int> d = starts(during);
        bool signoffThenGreeting = false;
        for (size_t i = 0; i + 2 < d.size(); i++)
        {
            signoffThenGreeting = signoffThenGreeting || (d[i] == 2 && d[i + 1] == 0 && d[i + 2] == 1);
        }
        check(signoffThenGreeting && noneCutShort(during), "arrival during the sign-off: it finishes, then a fresh greeting");
        check(s.size() >= 5 && s[0] == 0 && s[1] == 1 && s[2] == 2 && s[3] == 0 && s[4] == 1 && noneCutShort(run), "arrival after the sign-off: the rest loop gives way to a fresh greeting");
    }

    // ---- a single exported animation, no rest loop, no sign-off ----
    {
        Settings one = {-1, 0, -1, 30000, 4000, 1000, 4000, 0, 20000, 0};
        Run run = simulate(one, {3000}, 120000, [](unsigned long t) { return t >= 40000 && t < 60000; });
        std::vector<int> s = starts(run);
        bool allZero = !s.empty();
        for (int i : s)
        {
            allZero = allZero && i == 0;
        }
        check(run.events.size() >= 3 && run.events[0].kind == Order::STOP && allZero && s.size() >= 3 && run.events.back().kind == Order::STOP,
              "one animation, no cooldown: it replays while they stay, and stops when they go");
        check(noneCutShort(run), "one animation, no cooldown: nothing was cut short");
    }

    // ---- the same, with the config as shipped: no setting to change for one animation ----
    {
        Run run = simulate(standard, {90000}, 400000, [](unsigned long t) { return t >= 40000 && t < 150000; });
        std::vector<int> s = starts(run);
        bool onceEach = true;
        for (const Event &e : run.events)
        {
            onceEach = onceEach && !(e.kind == Order::START && (e.index != 0 || e.loop));
        }
        check(s.size() == 1 && onceEach && run.events[0].kind == Order::STOP && run.events[1].atMs >= 40000 && run.events[1].atMs < 40010,
              "one long animation, shipped settings: still until someone arrives, then it plays once");
        check(run.events.back().kind == Order::STOP && noneCutShort(run), "one long animation, shipped settings: it finishes after they go, then still");
        Run alone = simulate(standard, {90000}, 600000, [](unsigned long) { return false; });
        check(starts(alone).empty(), "one long animation, shipped settings: nobody there, nothing plays");
    }

    // ---- one 20 s animation and the 60 s cooldown: it plays from 40 s to 60 s, cooling until 120 s ----
    {
        std::vector<unsigned long> single = {20000};
        auto playedAt = [&](unsigned long runMs, const std::function<bool(unsigned long)> &motionAt) {
            Run run = simulate(standard, single, runMs, motionAt);
            std::vector<unsigned long> at;
            for (const Event &e : run.events)
            {
                if (e.kind == Order::START)
                {
                    at.push_back(e.atMs);
                }
            }
            check(noneCutShort(run), "  nothing was cut short");
            return at;
        };
        auto near = [](unsigned long at, unsigned long want) { return at >= want && at < want + 10; };
        std::vector<unsigned long> at = playedAt(400000, [](unsigned long t) { return t >= 40000 && t < 115000; });
        check(at.size() == 1, "cooldown: a sensor that stays on for 75 s still gets one play");
        at = playedAt(400000, [](unsigned long t) { return (t >= 40000 && t < 42000) || (t >= 70000 && t < 72000) || (t >= 117000 && t < 119000); });
        check(at.size() == 1, "cooldown: tripping it again during the cooldown does nothing, even right before the end");
        at = playedAt(250000, [](unsigned long t) { return t >= 40000; });
        check(at.size() == 3 && near(at[1], 120000) && near(at[2], 200000), "cooldown: a sensor that never goes quiet gets a play every 80 s");
        at = playedAt(400000, [](unsigned long t) { return (t >= 40000 && t < 42000) || (t >= 100000 && t < 125000); });
        check(at.size() == 2 && near(at[1], 120000), "cooldown: someone who comes during it and stays gets a play when it is over");
        at = playedAt(400000, [](unsigned long t) { return (t >= 40000 && t < 42000) || (t >= 150000 && t < 152000); });
        check(at.size() == 2 && near(at[1], 150000), "cooldown: someone who comes after it gets a play at once");
    }

    // ---- a sensor that has gone quiet must not start another, however short the pause ----
    {
        // 5 s animations, the sensor on for 4 s: it is quiet before the greeting ends, but the linger runs on
        bool quiet = true;
        for (unsigned long shift = 0; shift < 4000; shift += 200)
        {
            Run run = simulate(standard, {8000, 5000, 3000, 5000}, 80000, [=](unsigned long t) { return t >= 40000 + shift && t < 44000 + shift; });
            for (int i : starts(run))
            {
                quiet = quiet && i != 3;
            }
        }
        check(quiet, "no extra for someone the sensor has not seen since the greeting ended");
    }

    // ---- 25 days without a visitor, past the half way point of the clock ----
    {
        begin(standard, 1, 0);
        update(false, false, 30000);
        update(false, false, 1000000000UL);
        update(false, false, 2000000000UL);
        update(false, false, 2500000000UL);
        check(update(true, false, 2500000010UL).kind == Order::START, "25 days alone: the next visitor still gets the greeting");
    }

    // ---- the planned export of four: rest, greeting, sign-off, one extra ----
    {
        Run run = simulate(standard, {8000, 3000, 3000, 5000}, 120000, [](unsigned long t) { return t >= 40000 && t < 65000; });
        std::vector<int> s = starts(run);
        bool extras = s.size() >= 6;
        for (size_t i = 2; i + 2 < s.size(); i++)
        {
            extras = extras && s[i] == 3;
        }
        check(extras && s[0] == 0 && s[1] == 1 && s[s.size() - 2] == 2 && s.back() == 0 && noneCutShort(run),
              "four animations, shipped settings: rest, greeting, the extra while they stay, sign-off, rest");
    }

    // ---- parts named in the config that the export does not have ----
    {
        Run run = simulate(standard, {8000, 3000}, 120000, [](unsigned long t) { return t >= 40000 && t < 60000; });
        bool inRange = true;
        for (int i : starts(run))
        {
            inRange = inRange && i < 2;
        }
        check(inRange && run.events.size() >= 3, "two animations exported, three parts named: the missing sign-off is skipped, nothing out of range");
    }

    // ---- millis() wrapping round in the middle of a visit ----
    {
        Run wrapped = simulate(standard, eight, 120000, [](unsigned long t) { return t >= 40000 && t < 65000; }, 0xFFFFFFFFUL - 50000);
        std::vector<int> a = starts(visit), b = starts(wrapped);
        bool sameShape = a.size() >= 5 && b.size() >= 5 && b[0] == 0 && b[1] == 1 && b[b.size() - 2] == 2 && b.back() == 0;
        check(sameShape && noneCutShort(wrapped), "the clock wrapping at 50 s changes nothing");
    }

    printf("\n%s\n", failures == 0 ? "all checks passed" : "CHECKS FAILED");
    return failures == 0 ? 0 : 1;
}
