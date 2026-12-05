#include "PizzaShow.h"
#include "PizzaConfig.h"
#include "PizzaDebugDisplay.h"
#include "src/BottangoCore.h"

#if defined(PIZZA_DIRECTOR) && !defined(PIZZA_PIR_PIN)
#error "PIZZA_DIRECTOR needs PIZZA_PIR_PIN: the PIR is the only thing it has to go on"
#endif

#if defined(PIZZA_DIRECTOR) && defined(USE_CODE_COMMAND_STREAM)
#define PIZZA_DIRECTING
#include "PizzaDirector.h"
#include "src/ExportedAnimationPlaybackControl.h"
#endif

namespace PizzaShow
{
#ifdef PIZZA_DIRECTING
    namespace
    {
        bool directorBegun = false;

        // The driver has playback rules of its own, set per animation in Bottango's export
        // dialog: play on a pin, play when idle. Left on they would start animations behind
        // the director's back, so they are switched off here. "Play on start" cannot be
        // reached from outside the driver; the director's first order overrides it once
        // the PIR has warmed up.
        void takeOverPlayback()
        {
            for (int i = 0; i < ExportedAnimationPlaybackControl::animationConfigs.size(); i++)
            {
                ExportedAnimationPlaybackControl::AnimationConfiguration *config = ExportedAnimationPlaybackControl::animationConfigs.get(i);
                if (config != nullptr)
                {
                    config->playOnPin = 0;
                    config->idleAnim = 0;
                }
            }
            ExportedAnimationPlaybackControl::idleAnimIndex = -1;
        }

        void beginDirector()
        {
            takeOverPlayback();

            PizzaDirector::Settings settings;
            settings.rest = PIZZA_ANIM_REST;
            settings.greeting = PIZZA_ANIM_GREETING;
            settings.signoff = PIZZA_ANIM_SIGNOFF;
            settings.warmupMs = PIZZA_PIR_WARMUP_MS;
            settings.lingerMs = PIZZA_LINGER_MS;
            settings.gapMinMs = PIZZA_GAP_MIN_MS;
            settings.gapMaxMs = PIZZA_GAP_MAX_MS;
            settings.bitsBeforeBreather = PIZZA_BITS_BEFORE_BREATHER;
            settings.breatherMs = PIZZA_BREATHER_MS;
            PizzaDirector::begin(settings, GeneratedCodeAnimations::getAnimationCount(), millis());
        }
    } // namespace
#endif

    void begin()
    {
#ifdef PIZZA_PIR_PIN
        pinMode(PIZZA_PIR_PIN, PIZZA_PIR_INPUT);
#endif
    }

    void loop()
    {
#if defined(USE_CODE_COMMAND_STREAM) || defined(USE_SD_CARD_COMMAND_STREAM)
        CommandStreamProvider *player = BottangoCore::commandStreamProvider;
        if (player == nullptr)
        {
            return; // under live control
        }
        bool playing = player->streamIsInProgress();

#ifdef PIZZA_DIRECTING
        // at power on the driver first plays a "setup" stream that registers the servos
        // and puts them on their start pose. Nothing can start until that is done.
        if (playing && player->commandStreamIsSetup)
        {
            PizzaDebug::setActivity("setting up", false);
            return;
        }
        if (!directorBegun)
        {
            directorBegun = true;
            beginDirector();
        }

        bool motion = digitalRead(PIZZA_PIR_PIN) == PIZZA_PIR_ACTIVE;
        PizzaDirector::Order order = PizzaDirector::update(motion, playing, millis());
        if (order.kind == PizzaDirector::Order::START)
        {
            player->startCommandStream(order.index, order.loop);
        }
        else if (order.kind == PizzaDirector::Order::STOP)
        {
            player->stop();
        }
        PizzaDebug::setActivity(PizzaDirector::describe(), PizzaDirector::performing());
#else
        PizzaDebug::setActivity(playing ? "playing" : "idle", playing);
#endif
#endif
    }
} // namespace PizzaShow
