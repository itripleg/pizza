#include "PizzaShow.h"
#include "PizzaConfig.h"
#include "src/BottangoCore.h"

#if defined(PIZZA_DIRECTOR) && !defined(PIZZA_PIR_PIN)
#error "PIZZA_DIRECTOR needs PIZZA_PIR_PIN: the PIR is the only thing it has to go on"
#endif

#if defined(PIZZA_DIRECTOR) && defined(USE_CODE_COMMAND_STREAM)
#define PIZZA_DIRECTING
#include "PizzaDirector.h"
#include "src/ExportedAnimationPlaybackControl.h"
#endif

#if defined(USE_CODE_COMMAND_STREAM) && defined(__AVR_ATmega2560__)
#define PIZZA_CHECK_SIZE
#include <avr/pgmspace.h>
// from the linker: the first address after all the constant data (animations included)
extern "C" const char __ctors_start[];
#endif

namespace PizzaShow
{
#ifdef PIZZA_CHECK_SIZE
    namespace
    {
        // The driver reads animations with 16 bit addresses, so all constant data has to sit
        // in the first 64 KB of flash. A little over, and the sketch still compiles and
        // uploads, but the driver reads garbage, servo setup included. So stop before it
        // moves anything.
        void haltIfAnimationsTooBig()
        {
            const uint32_t end = pgm_get_far_address(__ctors_start);
            if (end <= 0x10000UL)
            {
                return;
            }
            // plain strings, not F(): those could be past the limit themselves
            Serial.begin(BAUD_RATE);
            pinMode(LED_BUILTIN, OUTPUT);
            while (true)
            {
                Serial.print("Animations too big by ");
                Serial.print(end - 0x10000UL);
                Serial.println(" bytes. Use fewer keyframes and export again.");
                for (uint8_t i = 0; i < 20; i++)
                {
                    digitalWrite(LED_BUILTIN, i & 1 ? LOW : HIGH);
                    delay(100);
                }
            }
        }
    } // namespace
#endif

#ifdef PIZZA_DIRECTING
    namespace
    {
        bool directorBegun = false;

        // The driver has playback rules of its own, set per animation in Bottango's export
        // dialog: play on a pin, play when idle. Left on they would start animations behind
        // the director's back, so they are switched off here. Two things slip through before
        // that happens, both during the PIR warm-up, and the director's first order overrides
        // them: "play on start", which cannot be reached from outside the driver, and one pin
        // trigger, which the driver can act on in the same loop that finishes the setup.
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
            // The driver's setup sets every "play on pin" pin to plain INPUT. If that is the
            // PIR pin, it would lose the pull-up a sensor that switches to ground needs.
            pinMode(PIZZA_PIR_PIN, PIZZA_PIR_INPUT);

            PizzaDirector::Settings settings;
            settings.rest = PIZZA_ANIM_REST;
            settings.greeting = PIZZA_ANIM_GREETING;
            settings.signoff = PIZZA_ANIM_SIGNOFF;
            settings.warmupMs = PIZZA_PIR_WARMUP_MS;
            settings.lingerMs = PIZZA_LINGER_MS;
            settings.gapMinMs = PIZZA_GAP_MIN_MS;
            settings.gapMaxMs = PIZZA_GAP_MAX_MS;
            settings.extrasBeforeBreather = PIZZA_EXTRAS_BEFORE_BREATHER;
            settings.breatherMs = PIZZA_BREATHER_MS;
            settings.cooldownMs = PIZZA_COOLDOWN_MS;
            PizzaDirector::begin(settings, GeneratedCodeAnimations::getAnimationCount(), millis());
        }
    } // namespace
#endif

    void begin()
    {
#ifdef PIZZA_CHECK_SIZE
        haltIfAnimationsTooBig();
#endif
#ifdef PIZZA_PIR_PIN
        pinMode(PIZZA_PIR_PIN, PIZZA_PIR_INPUT);
        pinMode(LED_BUILTIN, OUTPUT);
#endif
    }

    void loop()
    {
#ifdef PIZZA_DIRECTING
        CommandStreamProvider *player = BottangoCore::commandStreamProvider;
        if (player == nullptr)
        {
            return; // under live control
        }
        bool playing = player->streamIsInProgress();

        // at power on the driver first plays a "setup" stream that registers the servos
        // and puts them on their start pose. Nothing can start until that is done.
        if (playing && player->commandStreamIsSetup)
        {
            return;
        }
        if (!directorBegun)
        {
            directorBegun = true;
            beginDirector();
        }

        bool motion = digitalRead(PIZZA_PIR_PIN) == PIZZA_PIR_ACTIVE;
        digitalWrite(LED_BUILTIN, motion ? HIGH : LOW); // the Mega's own light: what the PIR says right now
        PizzaDirector::Order order = PizzaDirector::update(motion, playing, millis());
        if (order.kind == PizzaDirector::Order::START)
        {
            player->startCommandStream(order.index, order.loop);
        }
        else if (order.kind == PizzaDirector::Order::STOP)
        {
            player->stop();
        }
#endif
    }
} // namespace PizzaShow
