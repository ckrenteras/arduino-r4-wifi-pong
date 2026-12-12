#include "physics.h"
#ifdef TESTING
#include "../../test/call_log.h"
#endif

static constexpr float START_SPEED[3] = {0.25f, 0.5f, 0.75f};
int speedMode = 0; // 0 = slow, 1 = medium, 2 = fast

volatile int p1Analog = 0, p2Analog = 0;
extern volatile bool inWiFiMode;
// extern volatile SoundType clientSound;
int score1 = 0, score2 = 0;
volatile int pointWinner = 0;
volatile float ballX = 0.0f, ballY = 0.0f;
static volatile float ballXVelocity = 0.0f, ballYVelocity = 0.0f;
volatile int paddle1Y = 0, paddle2Y = 0;
static volatile int rallyCount = 0;
static volatile float currentSpeed = 0.0f, currentMaxY = 0.0f;
static float serveDir = 1.0f;

volatile int paddleHitCount = 0; // for sound

// Set scores to 0 and randomize first serve direction using clock
// Call to prep serve (defined below)
// Called on each new game
void resetGame()
{
#ifdef TESTING
    logCall(C_RESET_GAME);
#endif
    score1 = 0;
    score2 = 0;
    serveDir = (millis() & 1) ? 1.0f : -1.0f;
    prepServe();
}

// Reset ball position, game speed, ball velocity, point winnter, and rally count variables
void prepServe()
{
#ifdef TESTING
    logCall(C_PREP_SERVE);
#endif
    ballX = SCREEN_WIDTH / 2 - BALL_SIZE / 2;
    ballY = SCREEN_HEIGHT / 2 - BALL_SIZE / 2;
    currentSpeed = START_SPEED[speedMode];
    currentMaxY = currentSpeed * 0.8f;
    // TODO: make serve not always go to the right
    ballXVelocity = currentSpeed * serveDir;
    ballYVelocity = 0.0f;
    pointWinner = 0;
    rallyCount = 0;
}

// xDir is -1.0 or 1.0
// inline so that we eliminate function call overhead
//  Helper function to help determine new ball velocity upon collisions
// updates rallyCount and currentSpeed variables
static inline void processPaddleHit(float hitPaddleY, float xDir)
{
    ++paddleHitCount;
    ++rallyCount;
    if (((rallyCount & 0b111) == 0b101) && currentSpeed < 7.0f)
    {
        currentSpeed += 0.1f;
        currentMaxY += 0.08f; // always 4/5ths of currentSpeed
    }

    // relative hit position ranges from -1 at the top edge to 1 at the bottom edge
    float paddleCenter = hitPaddleY + PADDLE_HEIGHT / 2.0f;
    float ballCenter = ballY + BALL_SIZE / 2.0f;
    float relativeHit = (ballCenter - paddleCenter) / (PADDLE_HEIGHT / 2.0f);

    // clamp for corner cases
    if (relativeHit > 1.0f)
    {
        relativeHit = 1.0f;
    }
    if (relativeHit < -1.0f)
    {
        relativeHit = -1.0f;
    }

    // simulate a curved paddle
    float curvedHit = relativeHit * relativeHit;
    if (relativeHit < 0.0f)
    {
        curvedHit = -curvedHit;
    }

    float newYVelocity = curvedHit * currentMaxY;
    if (newYVelocity == 0.0f)
    {
        newYVelocity = ballYVelocity * 0.25f;
    }
    ballYVelocity = newYVelocity;

    // calculate x velocity with Pythagorean theorem; this is fast because
    // our hardware has an FPU
    ballXVelocity = xDir * sqrtf((currentSpeed * currentSpeed) - (ballYVelocity * ballYVelocity));
}

// Check current ball height to see if ball has collided with a wall,
// paddle, or if it has passed a paddle (end of point)
static void checkCollisions()
{
    // clientSound = SOUND_NONE;
    // top and bottom walls
    if (ballY <= 0)
    {
        ballY = 0;
        ballYVelocity = -ballYVelocity;
        ++paddleHitCount;
    }
    else if (ballY >= SCREEN_HEIGHT - BALL_SIZE)
    {
        ballY = SCREEN_HEIGHT - BALL_SIZE;
        ballYVelocity = -ballYVelocity;
        ++paddleHitCount;
    }

    // paddle collisions
    if ((ballX <= PADDLE_X_OFFSET + PADDLE_WIDTH) && (ballX + BALL_SIZE >= PADDLE_X_OFFSET))
    {
        if (ballY <= paddle1Y + PADDLE_HEIGHT && ballY + BALL_SIZE >= paddle1Y)
        {
            // rubberband ball outside of paddle
            ballX = PADDLE_X_OFFSET + PADDLE_WIDTH;
            processPaddleHit(paddle1Y, 1.0f);
        }
    }

    if ((ballX + BALL_SIZE >= SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH) && (ballX <= SCREEN_WIDTH - PADDLE_X_OFFSET))
    {
        if (ballY <= paddle2Y + PADDLE_HEIGHT && ballY + BALL_SIZE >= paddle2Y)
        {
            // rubberband ball outside of paddle
            ballX = SCREEN_WIDTH - PADDLE_X_OFFSET - PADDLE_WIDTH - BALL_SIZE;
            processPaddleHit(paddle2Y, -1.0f);
        }
    }

    // scoring
    if (ballX < 0)
    {
        pointWinner = 2; // right side (P2) wins point
        serveDir = -1.0f;
    }
    else if (ballX > SCREEN_WIDTH)
    {
        pointWinner = 1;
        serveDir = 1.0f;
    }
}

// triggered arbitrarily often by an ISR; it is fine that this hijacks game loop execution since it takes negligible time to execute
// Updates canonical position of ball according to in-game physics
// Maps potentiometer adc values to paddle height on display
void updatePhysics(timer_callback_args_t *arg)
{
    p1Analog = analogRead(P1_POT_PIN);
    if (!inWiFiMode)
    {
        p2Analog = analogRead(P2_POT_PIN);
    }

    if (((currentState == PLAYING) || (currentState == SERVE)) && pointWinner == 0)
    {
        paddle1Y = map(p1Analog, 0, 4095, SCREEN_HEIGHT - PADDLE_HEIGHT, 0);
        if (!inWiFiMode)
        {
            paddle2Y = map(p2Analog, 0, 4095, SCREEN_HEIGHT - PADDLE_HEIGHT, 0);
        }
        if (currentState == PLAYING)
        {
            ballX += ballXVelocity;
            ballY += ballYVelocity;
            checkCollisions();
        }
    }
}