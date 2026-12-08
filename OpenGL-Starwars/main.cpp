#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp> //core glm functionality
#include <glm/gtc/matrix_transform.hpp> //glm extension for generating common transformation matrices
#include <glm/gtc/matrix_inverse.hpp> //glm extension for computing inverse matrices
#include <glm/gtc/type_ptr.hpp> //glm extension for accessing the internal data structure of glm types

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"

#include <iostream>
#include <cmath>
#include <algorithm>
#include "SkyBox.hpp"

#define ShipLaserSpeed 2.0f

// window
gps::Window myWindow;

// matrices
glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// light parameters
glm::vec3 lightDir;
glm::vec3 lightColor;

// shader uniform locations
GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;

// camera
gps::Camera myCamera(
    glm::vec3(0.0f, 0.0f, 3.0f),
    glm::vec3(0.0f, 0.0f, -10.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

GLfloat cameraSpeed = 10.0f;

GLboolean pressedKeys[1024];

glm::vec3 ImperialFleetPositionDefault(0.0f, -10.0f, -100.0f);
glm::vec3 xwingFleetPositionDefault(0.0f, 0.0f, 500.0f);
glm::vec3 cruiserFleetPositionDefault(0.0f, 20.0f, 950.0f);
glm::vec3 awingFleetPositionDefault(0.0f, 0.0f, 880.0f);

glm::vec3 ImperialFleetPosition(0.0f, -10.0f, -100.0f);
GLfloat capitalShipSpeed = 0.1f;

glm::vec3 xwingFleetPosition(0.0f, 0.0f, 500.0f);
GLfloat smallShipSpeed = 0.7f;

glm::vec3 cruiserFleetPosition(0.0f, 20.0f, 950.0f);

glm::vec3 awingFleetPosition(0.0f, 0.0f, 880.0f);

glm::vec3 sunPosition = glm::vec3(3000.0f, 3000.0f, 3000.0f);
glm::vec3 lightPosition = glm::vec3(0.0f, 50.0f, -2500.0f);

gps::Model3D laserBeam;
float beamProgress = 0.0f; // 0.0 = Death Star, 1.0 = Cruiser
glm::vec3 dsDishPos(130.0f, 200.0f, -800.0f); 

static int displayMode = 0;

// SHIP DATA STRUCTURE
enum ShipState {
    APPROACHING,
    EVASIVE_TURN,
    EVASIVE_RUN,
    STABILIZE,
    RETURNING,
    RESET_TURN
};

struct Ship {
    glm::vec3 position; // World Position
    glm::vec3 rotation; // Euler Angles: x=Pitch, y=Yaw, z=Roll
    float speed;        // Individual speed
    ShipState state = APPROACHING;
    float stateTimer = 0.0f;
};

struct LaserShot {
    bool active = false;
    float progress = 0.0f;      // 0.0 = Start, 1.0 = Target
    glm::vec3 startPos;         // Origin
    Ship* targetShip = nullptr; // Target
};

LaserShot isdLasers[7];

glm::vec3 isdOffsets[] = {
    glm::vec3(0.0f,  0.0f,   0.0f),       // Key 1 (Center Leader)
    glm::vec3(-80.0f,  0.0f,  80.0f),     // Key 2 (Left Wing)
    glm::vec3(80.0f,  0.0f,  80.0f),      // Key 3 (Right Wing)
    glm::vec3(-160.0f, 0.0f, 160.0f),     // Key 4
    glm::vec3(160.0f, 0.0f, 160.0f),      // Key 5
    glm::vec3(-240.0f, 0.0f, 240.0f),     // Key 6
    glm::vec3(240.0f, 0.0f, 240.0f)       // Key 7
};

glm::vec3 cruisersOffsets[] = {
        glm::vec3(-250.0f,  0.0f,  0.0f), // Left
        glm::vec3(0.0f,  0.0f,  0.0f),    // Center
        glm::vec3(250.0f,  0.0f,  0.0f)   // Right
};

// Death Star Logic State
int deathStarStage = 0;
// 0 = Ready
// 1 = Firing at Center
// 2 = Exploding Center
// 3 = Firing at Right
// 4 = Exploding Right
// 5 = Finished

bool isCruiserDestroyed[3] = { false, false, false };
float explosionTimers[3] = { 0.0f, 0.0f, 0.0f };

int isdKeys[] = { GLFW_KEY_1, GLFW_KEY_2, GLFW_KEY_3, GLFW_KEY_4, GLFW_KEY_5, GLFW_KEY_6, GLFW_KEY_7 };

struct RebelLaserShot {
    bool active = false;
    float progress = 0.0f;
    glm::vec3 startPos;
    int targetISDIndex; // Index 0-7 of the ISD array
};

std::vector<RebelLaserShot> rebelLasers; // Vector to store the volley

//Fog effect
int fogInit = 0;
GLint fogInitLoc;

// Global Fleets
std::vector<Ship> xWings;
std::vector<Ship> aWings;

// Flags
bool shipsInitialized = false;
bool isSpaceHeld = false;
double lastFrameTime = 0.0;
bool hasHit = false;

// models
gps::Model3D sun;
//Empire
gps::Model3D isd1;
gps::Model3D deathStar;

//Rebel Alliance
gps::Model3D xwing;
gps::Model3D awing;
gps::Model3D cruiser;
gps::Model3D transport;
gps::Model3D explosion;
gps::Model3D redLaserBeam;
GLfloat angle;

// shaders
gps::Shader myBasicShader;
gps::Shader explosionShader;
gps::Shader shockwaveShader;
gps::Shader particleShader;

//skybox
gps::SkyBox mySkyBox;
gps::Shader skyboxShader;

float explosionProgress = 0.0f; // 0.0 = Start, 1.0 = Finished
float explosionSpeed = 0.45f;   // ~2.2 seconds for a full capital-ship detonation
float explosionSimTime = 0.0f;  // Advances only while simulation runs (SPACE held)

// Realistic explosion sub-blasts, shockwave & 3D particle system
struct SubBlast {
    glm::vec3 localOffset;
    glm::vec3 rotAxis;
    float initialAngle;
    float rotSpeed;
    float delay;
    float duration;
    float maxScale;
    float seed;
    float intensity;
};

struct CruiserExplosion {
    bool active = false;
    glm::vec3 origin = glm::vec3(0.0f);
    glm::vec3 shockwaveTilt = glm::vec3(0.0f);
    float shockwaveSeed = 0.0f;
    std::vector<SubBlast> subBlasts;
};

struct ExplosionParticle {
    glm::vec3 pos;
    glm::vec3 vel;
    float life = 0.0f;
    float maxLife = 1.0f;
    float startSize = 1.0f;
    float endSize = 1.0f;
    float rotation = 0.0f;
    float rotSpeed = 0.0f;
    int type = 0; // 0 = spark/ember, 1 = fire/smoke puff, 2 = hull debris
};

struct ParticleInstanceGPU {
    glm::vec3 pos;
    float size;
    glm::vec4 color;
    float type;
    float rotation;
};

constexpr int MAX_EXPLOSION_PARTICLES = 1024;
CruiserExplosion cruiserExplosions[3];
std::vector<ExplosionParticle> explosionParticles;

GLuint shockwaveVAO = 0, shockwaveVBO = 0;
GLuint particleVAO = 0, particleQuadVBO = 0, particleInstanceVBO = 0;

// Subtle camera shake on Death Star impact
float cameraShakeTimer = 0.0f;
const float cameraShakeDuration = 0.45f;
glm::vec3 cameraShakeOrigin = glm::vec3(0.0f);

static float randRange(float minVal, float maxVal) {
    return minVal + ((float)(rand() % 10000) / 10000.0f) * (maxVal - minVal);
}

void triggerCruiserExplosion(int cruiserIndex) {
    if (cruiserIndex < 0 || cruiserIndex >= 3) return;

    CruiserExplosion& exp = cruiserExplosions[cruiserIndex];
    exp.active = true;
    exp.origin = cruiserFleetPosition + cruisersOffsets[cruiserIndex];
    exp.shockwaveTilt = glm::vec3(
        glm::radians(randRange(8.0f, 20.0f)),
        glm::radians(randRange(0.0f, 360.0f)),
        glm::radians(randRange(-15.0f, 15.0f))
    );
    exp.shockwaveSeed = randRange(0.0f, 100.0f);
    exp.subBlasts.clear();

    explosionTimers[cruiserIndex] = 0.002f;

    auto makeAxis = []() {
        glm::vec3 a(randRange(-1.0f, 1.0f), randRange(-1.0f, 1.0f), randRange(-1.0f, 1.0f));
        if (glm::length(a) < 0.01f) a = glm::vec3(0.0f, 1.0f, 0.0f);
        return glm::normalize(a);
    };

    // 1. Blazing primary core blast
    exp.subBlasts.push_back({
        glm::vec3(0.0f, 0.0f, 0.0f),
        makeAxis(), randRange(0.0f, 6.28f), randRange(-0.9f, 0.9f),
        0.0f, 0.72f, 44.0f, randRange(1.0f, 50.0f), 1.35f
    });

    // 2. Five staggered secondary hull blasts along the 70-unit cruiser body
    const float hullZOffsets[5] = { -26.0f, -13.0f, 5.0f, 17.0f, 27.0f };
    for (int k = 0; k < 5; k++) {
        exp.subBlasts.push_back({
            glm::vec3(randRange(-6.0f, 6.0f), randRange(-4.0f, 5.0f), hullZOffsets[k] + randRange(-3.0f, 3.0f)),
            makeAxis(), randRange(0.0f, 6.28f), randRange(-1.2f, 1.2f),
            0.02f + k * 0.03f, randRange(0.62f, 0.85f), randRange(22.0f, 35.0f),
            randRange(1.0f, 100.0f), 1.15f
        });
    }

    // 3. Larger outer billowing fire-to-smoke cloud
    exp.subBlasts.push_back({
        glm::vec3(randRange(-4.0f, 4.0f), 2.0f, randRange(-5.0f, 5.0f)),
        makeAxis(), randRange(0.0f, 6.28f), randRange(-0.5f, 0.5f),
        0.05f, 0.95f, 58.0f, randRange(1.0f, 100.0f), 0.92f
    });

    // Helper to get random unit direction on sphere
    auto randomDir = []() {
        float theta = randRange(0.0f, 6.2831853f);
        float z = randRange(-1.0f, 1.0f);
        float r = sqrtf(std::max(0.0f, 1.0f - z * z));
        return glm::vec3(r * cosf(theta), z, r * sinf(theta));
    };

    // 4. Spawn 3D particles along the cruiser hull
    auto spawnParticle = [&](int type) {
        if ((int)explosionParticles.size() >= MAX_EXPLOSION_PARTICLES) return;
        ExplosionParticle p;
        p.type = type;
        glm::vec3 hullOffset(randRange(-7.0f, 7.0f), randRange(-4.5f, 5.5f), randRange(-30.0f, 30.0f));
        p.pos = exp.origin + hullOffset;

        glm::vec3 dir = randomDir();
        // Bias velocity slightly outward from cruiser center for natural radial burst
        if (glm::length(hullOffset) > 1.0f) {
            dir = glm::normalize(dir * 0.7f + glm::normalize(hullOffset) * 0.3f);
        }

        p.rotation = randRange(0.0f, 6.2831853f);
        if (type == 0) { // Sparks / embers
            p.vel = dir * randRange(50.0f, 165.0f);
            p.maxLife = randRange(0.75f, 2.1f);
            p.startSize = randRange(3.0f, 6.5f);
            p.endSize = randRange(0.4f, 1.2f);
            p.rotSpeed = randRange(-4.0f, 4.0f);
        }
        else if (type == 1) { // Billowing fire / smoke puffs
            p.vel = dir * randRange(18.0f, 62.0f);
            p.maxLife = randRange(1.3f, 2.7f);
            p.startSize = randRange(10.0f, 20.0f);
            p.endSize = randRange(26.0f, 46.0f);
            p.rotSpeed = randRange(-1.2f, 1.2f);
        }
        else { // Tumbling hull debris chunks
            p.vel = dir * randRange(24.0f, 92.0f);
            p.maxLife = randRange(2.0f, 3.8f);
            p.startSize = randRange(2.8f, 7.0f);
            p.endSize = p.startSize;
            p.rotSpeed = randRange(-6.0f, 6.0f);
        }
        p.life = 0.0f;
        explosionParticles.push_back(p);
    };

    for (int i = 0; i < 130; i++) spawnParticle(0);
    for (int i = 0; i < 65; i++)  spawnParticle(1);
    for (int i = 0; i < 65; i++)  spawnParticle(2);

    // 5. Trigger subtle distance-attenuated camera shake
    cameraShakeTimer = cameraShakeDuration;
    cameraShakeOrigin = exp.origin;
}

void updateExplosions(float deltaTime) {
    explosionSimTime += deltaTime;

    for (int i = 0; i < 3; i++) {
        if (!cruiserExplosions[i].active) continue;

        // Keep explosion drifting smoothly with the cruiser's momentum
        cruiserExplosions[i].origin.z -= capitalShipSpeed * 0.5f;

        // Delay hiding the cruiser briefly so the initial flash engulfs the hull
        if (!isCruiserDestroyed[i] && explosionTimers[i] >= 0.14f) {
            isCruiserDestroyed[i] = true;
        }

        if (explosionTimers[i] >= 1.0f) {
            cruiserExplosions[i].active = false;
        }
    }

    for (auto it = explosionParticles.begin(); it != explosionParticles.end(); ) {
        it->life += deltaTime;
        if (it->life >= it->maxLife) {
            it = explosionParticles.erase(it);
            continue;
        }

        it->pos += it->vel * deltaTime;
        it->rotation += it->rotSpeed * deltaTime;

        // Fire/smoke puffs decelerate into billowing clouds; sparks & debris keep coasting
        float drag = (it->type == 1) ? 0.85f : (it->type == 0 ? 0.35f : 0.10f);
        it->vel *= std::max(0.0f, 1.0f - drag * deltaTime);

        ++it;
    }

    if (cameraShakeTimer > 0.0f) {
        cameraShakeTimer = std::max(0.0f, cameraShakeTimer - deltaTime);
    }
}

GLenum glCheckError_(const char* file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
        case GL_INVALID_ENUM:
            error = "INVALID_ENUM";
            break;
        case GL_INVALID_VALUE:
            error = "INVALID_VALUE";
            break;
        case GL_INVALID_OPERATION:
            error = "INVALID_OPERATION";
            break;
        case GL_OUT_OF_MEMORY:
            error = "OUT_OF_MEMORY";
            break;
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            error = "INVALID_FRAMEBUFFER_OPERATION";
            break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow* window, int width, int height) {
    fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);
    //TODO
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        }
        else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
    if (key == GLFW_KEY_T && action == GLFW_PRESS) {
        displayMode++;
        if (displayMode > 2) displayMode = 0;

        switch (displayMode) {
        case 0: // Solid / Smooth
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            break;

        case 1: // Wireframe
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            break;

        case 2: // Polygonal 
            glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
            break;
        }
    }
    if (key == GLFW_KEY_G && action == GLFW_PRESS) {
        fogInit = !fogInit; 
        myBasicShader.useShaderProgram();
        glUniform1i(fogInitLoc, fogInit); 
    }
}

bool firstMouse = false;
double lastX, lastY;
float pitch = 0.0f, yaw = -90.0f;
void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    //glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    /*if (yaw > 89.0f)
        yaw = 89.0f;
    if (yaw < -89.0f)
        yaw = -89.0f;*/

    myCamera.rotate(pitch, yaw);

}

void initFighterFleets() {
    if (shipsInitialized) return; // Only run once

    // SETUP X-WINGS (5 Squadrons of 5)
    glm::vec3 xWingOffsets[] = {
        glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(-15.0f, 0.0f, 15.0f),
        glm::vec3(15.0f, 0.0f, 15.0f), glm::vec3(-30.0f, 0.0f, 30.0f), glm::vec3(30.0f, 0.0f, 30.0f)
    };
    glm::vec3 xSquadCenters[] = {
        glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(-150.0f, 30.0f, 50.0f),
        glm::vec3(150.0f, 30.0f, 50.0f), glm::vec3(-150.0f, -30.0f, 50.0f), glm::vec3(150.0f, -30.0f, 50.0f)
    };

    for (int s = 0; s < 5; s++) {
        for (int i = 0; i < 5; i++) {
            Ship sX;
            // Start Position: Default Fleet Pos + Squadron + Offset
            sX.position = glm::vec3(0.0f, 0.0f, 500.0f) + xSquadCenters[s] + xWingOffsets[i];

            // Start Rotation: Face the Empire (-Z direction, which is 180 degrees Yaw)
            sX.rotation = glm::vec3(0.0f, glm::radians(180.0f), 0.0f);

            // Initial Banking for formation look
            if (s == 1 || s == 3) sX.rotation.z = glm::radians(-15.0f);
            if (s == 2 || s == 4) sX.rotation.z = glm::radians(15.0f);

            sX.speed = 4.0f; // Small Ship Speed
            xWings.push_back(sX);
        }
    }

    // SETUP A-WINGS (3 Squadrons of 3) 
    glm::vec3 aOffsets[] = { glm::vec3(-10.0f, 5.0f, -10.0f), glm::vec3(0.0f, 10.0f, 0.0f), glm::vec3(10.0f, 5.0f, 10.0f) };
    glm::vec3 aCenters[] = { glm::vec3(-100.0f, 80.0f, 0.0f), glm::vec3(100.0f, 80.0f, 0.0f), glm::vec3(0.0f, 120.0f, 50.0f) };

    for (int s = 0; s < 3; s++) {
        for (int i = 0; i < 3; i++) {
            Ship sA;
            sA.position = glm::vec3(0.0f, 0.0f, 880.0f) + aCenters[s] + aOffsets[i];
            sA.rotation = glm::vec3(0.0f, glm::radians(180.0f), 0.0f);

            if (s == 0) sA.rotation.z = glm::radians(-30.0f);
            if (s == 1) sA.rotation.z = glm::radians(30.0f);

            sA.speed = 5.0f;
            aWings.push_back(sA);
        }
    }
    shipsInitialized = true;
}

void updateShips(float deltaTime, bool fightActive) {

    auto updateFleet = [&](std::vector<Ship>& fleet, bool canDoManeuver) {

        // Define boundaries
        float empireLine = ImperialFleetPosition.z + 50.0f; // turn back
        float rebelLine = cruiserFleetPosition.z - 50.0f;     // reset

        for (auto& ship : fleet) {
            ship.stateTimer += deltaTime;

            switch (ship.state) {

                // PHASE 0: The Approach (-Z)
            case APPROACHING:
            {
                // Random Jitter
                if (fightActive) {
                    float rPitch = ((rand() % 1000) / 1000.0f - 0.5f) * 2.0f;
                    float rYaw = ((rand() % 1000) / 1000.0f - 0.5f) * 2.0f;
                    float rRoll = ((rand() % 1000) / 1000.0f - 0.5f) * 2.0f;
                    ship.rotation.x += rPitch * deltaTime * 2.5f;
                    ship.rotation.y += rYaw * deltaTime * 2.5f;
                    ship.rotation.z += rRoll * deltaTime * 4.0f;
                }

                // Move forward based on nose direction
                glm::vec3 forward;
                forward.x = sin(ship.rotation.y) * cos(ship.rotation.x);
                forward.y = -sin(ship.rotation.x);
                forward.z = cos(ship.rotation.y) * cos(ship.rotation.x);
                forward = glm::normalize(forward);
                ship.position += forward * (ship.speed * 60.0f * deltaTime);

                // Check Arrival at Empire
                if (canDoManeuver && ship.position.z < empireLine) {
                    ship.state = EVASIVE_TURN;
                    ship.stateTimer = 0.0f;
                }
            }
            break;

            // PHASE 1: Turn 180 to face Home
            case EVASIVE_TURN:
            {
                // Rotate Yaw 180 degrees (PI)
                ship.rotation.y += 3.14159f * deltaTime; // 1 second turn
                ship.position.z -= 10.0f * deltaTime;    // Momentum drift

                if (ship.stateTimer >= 1.0f) {
                    ship.state = EVASIVE_RUN;
                    ship.stateTimer = 0.0f;
                }
            }
            break;

            // PHASE 2: Attack Run (Jittery escape)
            case EVASIVE_RUN:
            {
                ship.position.z += (ship.speed * 80.0f) * deltaTime; // Fly +Z

                // Jitter
                ship.rotation.x += sin(glfwGetTime() * 15.0f) * 3.0f * deltaTime;
                ship.rotation.z += cos(glfwGetTime() * 10.0f) * 3.0f * deltaTime;

                if (ship.stateTimer >= 2.0f) {
                    ship.state = STABILIZE;
                    ship.stateTimer = 0.0f;
                }
            }
            break;

            // PHASE 3: Stabilize
            case STABILIZE:
            {
                float lerpSpeed = 2.0f * deltaTime;
                ship.rotation.x = ship.rotation.x * (1.0f - lerpSpeed);
                ship.rotation.z = ship.rotation.z * (1.0f - lerpSpeed);

                ship.position.z += (ship.speed * 80.0f) * deltaTime;

                if (ship.stateTimer >= 1.5f) {
                    ship.state = RETURNING;
                    ship.stateTimer = 0.0f;
                }
            }
            break;

            // PHASE 4: Return to MCs (Flying +Z smoothly)
            case RETURNING:
            {
                // Just fly straight towards Rebel Fleet (+Z)
                ship.position.z += (ship.speed * 80.0f) * deltaTime;

                // Check Arrival at Rebel Fleet
                if (ship.position.z > rebelLine) {
                    ship.state = RESET_TURN;
                    ship.stateTimer = 0.0f;
                }
            }
            break;

            // PHASE 5: Reset Turn (Turn 180 to face Empire again)
            case RESET_TURN:
            {
                // Rotate Yaw 180 degrees (PI) to face -Z again
                ship.rotation.y += 3.14159f * deltaTime;

                // Slight forward momentum so they don't stop dead
                ship.position.z += 10.0f * deltaTime;

                if (ship.stateTimer >= 1.0f) {
                    // RESTART THE LOOP
                    ship.state = APPROACHING;
                    ship.stateTimer = 0.0f;

                    // Reset Pitch/Roll to perfectly 0 to clean up accumulation errors
                    ship.rotation.x = 0.0f;
                    ship.rotation.z = 0.0f;
                }
            }
            break;
            }
        }
        };

    updateFleet(xWings, true);
    updateFleet(aWings, true);
}

void fireISDLaser(LaserShot& laser, glm::vec3 shooterPos) {
    if (laser.active) return; // Already firing
    if (xWings.empty() && aWings.empty()) return; // No targets

    // Set Start Position
    laser.startPos = shooterPos;
    laser.progress = 0.0f;
    laser.active = true;

    // Pick Random Target
    bool pickXWing = (rand() % 2 == 0);

    if (pickXWing && !xWings.empty()) {
        int index = rand() % xWings.size();
        laser.targetShip = &xWings[index];
    }
    else if (!aWings.empty()) {
        int index = rand() % aWings.size();
        laser.targetShip = &aWings[index];
    }
    else if (!xWings.empty()) {
        int index = rand() % xWings.size();
        laser.targetShip = &xWings[index];
    }
}

void fireRebelVolley() {

    auto addShot = [](glm::vec3 start) {
        RebelLaserShot shot;
        shot.active = true;
        shot.progress = 0.0f;
        shot.startPos = start;
        shot.targetISDIndex = rand() % 7; // Pick random ISD (0 to 6)
        rebelLasers.push_back(shot);
        };

    // 1. All X-Wings Fire
    for (const auto& ship : xWings) {
        addShot(ship.position);
    }

    // 2. All A-Wings Fire
    for (const auto& ship : aWings) {
        addShot(ship.position);
    }
}

void processMovement() {
    if (!shipsInitialized) initFighterFleets();

    double currentTime = glfwGetTime();
    float deltaTime = (float)(currentTime - lastFrameTime);
    lastFrameTime = currentTime;
    if (deltaTime > 0.05f) deltaTime = 0.05f;

    // Camera
    if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
    if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
    if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT, cameraSpeed);
    if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
    if (pressedKeys[GLFW_KEY_Q]) {
        angle -= 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
    }
    if (pressedKeys[GLFW_KEY_E]) {
        angle += 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
    }

    if (pressedKeys[GLFW_KEY_SPACE]) {
        isSpaceHeld = true;
        updateShips(deltaTime, true);
        ImperialFleetPosition.z += capitalShipSpeed;
        cruiserFleetPosition.z -= capitalShipSpeed;

        if (deathStarStage == 0) deathStarStage = 1;

        // STAGE 1: Fire at Center Cruiser (Index 1)
        if (deathStarStage == 1) {
            beamProgress += 0.3f * deltaTime; // Beam Speed
            if (beamProgress >= 1.0f) {
                beamProgress = 0.0f;          // Reset beam for next shot
                triggerCruiserExplosion(1);   // Detonate Center Cruiser
                deathStarStage = 2;           // Move to Explosion
            }
        }
        // STAGE 2: Explode Center
        else if (deathStarStage == 2) {
            explosionTimers[1] += deltaTime * explosionSpeed;
            if (explosionTimers[1] >= 1.0f) {
                explosionTimers[1] = 1.0f;
                isCruiserDestroyed[1] = true;
                deathStarStage = 3; // Finished exploding, target next ship
            }
        }
        // STAGE 3: Fire at Right Cruiser (Index 2)
        else if (deathStarStage == 3) {
            beamProgress += 0.3f * deltaTime;
            if (beamProgress >= 1.0f) {
                beamProgress = 0.0f;
                triggerCruiserExplosion(2);   // Detonate Right Cruiser
                deathStarStage = 4;
            }
        }
        // STAGE 4: Explode Right
        else if (deathStarStage == 4) {
            explosionTimers[2] += deltaTime * explosionSpeed;
            if (explosionTimers[2] >= 1.0f) {
                explosionTimers[2] = 1.0f;
                isCruiserDestroyed[2] = true;
                deathStarStage = 5; // Sequence Complete
            }
        }
        updateExplosions(deltaTime);
        // ISD Fire
        for (int i = 0; i < 7; i++) {
            if (pressedKeys[isdKeys[i]]) {
                // Calculate Turret Position: Fleet Pos + Ship Offset + Turret Offset
                // Turret Offset to shoot from the nose/hangar
                glm::vec3 turretPos = ImperialFleetPosition + isdOffsets[i] + glm::vec3(0.0f, -10.0f, 50.0f);

                fireISDLaser(isdLasers[i], turretPos);
            }

            // 2. Update Progress (Only if active)
            if (isdLasers[i].active && isdLasers[i].targetShip != nullptr) {
                isdLasers[i].progress += ShipLaserSpeed * deltaTime;

                if (isdLasers[i].progress >= 1.0f) {
                    isdLasers[i].progress = 1.0f;
                    isdLasers[i].active = false; // Reset after hit
                }
            }
        }
        // Rebel small ships fire
        if (pressedKeys[GLFW_KEY_P]) {
            fireRebelVolley();
        }

        // 2. Update Rebel Lasers (Move them forward)
        for (auto it = rebelLasers.begin(); it != rebelLasers.end(); ) {
            if (it->active) {
                it->progress += ShipLaserSpeed * deltaTime; 

                if (it->progress >= 1.0f) {
                    it->active = false;
                    it = rebelLasers.erase(it); // Remove hit shots
                }
                else {
                    ++it;
                }
            }
            else {
                ++it;
            }
        }
    }
    else {
        isSpaceHeld = false;
    }

    if (pressedKeys[GLFW_KEY_P]) {
        fireRebelVolley();
    }

    // RESET logic
    if (pressedKeys[GLFW_KEY_K]) {
        hasHit = false;
        explosionProgress = 0.0f; // Reset explosion
        ImperialFleetPosition = ImperialFleetPositionDefault;
        cruiserFleetPosition = cruiserFleetPositionDefault;
        xWings.clear();
        aWings.clear();
        shipsInitialized = false;
        isSpaceHeld = false;
        for (int i = 0; i < 7; i++) {
            isdLasers[i].active = false;
            isdLasers[i].progress = 0.0f;
            isdLasers[i].targetShip = nullptr;
        }
        deathStarStage = 0;
        beamProgress = 0.0f;
        for (int i = 0; i < 3; i++) {
            isCruiserDestroyed[i] = false;
            explosionTimers[i] = 0.0f;
            cruiserExplosions[i].active = false;
            cruiserExplosions[i].subBlasts.clear();
        }
        explosionParticles.clear();
        explosionSimTime = 0.0f;
        cameraShakeTimer = 0.0f;
        rebelLasers.clear();
    }

    // Shader updates
    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
}


void renderRebelLasers(gps::Shader shader) {
    shader.useShaderProgram();

    for (const auto& laser : rebelLasers) {
        if (!laser.active) continue;

        glm::vec3 start = laser.startPos;

        // Calculate Target Position: Fleet Pos + ISD Offset
        // offset (0, 10, 50) to hit the hull, not the center pivot
        glm::vec3 target = ImperialFleetPosition + isdOffsets[laser.targetISDIndex] + glm::vec3(0.0f, 10.0f, 50.0f);

        glm::vec3 currentPos = start + (target - start) * laser.progress;

        // RED LIGHT
        glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(currentPos));
        glm::vec3 redColor = glm::vec3(5.0f, 0.0f, 0.0f); // Bright Red
        glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(redColor));

        // RENDER BEAM
        glm::mat4 modelBeam = glm::mat4(1.0f);
        modelBeam = glm::translate(modelBeam, currentPos);

        // Orientation
        if (glm::length(target - start) > 0.1f) {
            glm::mat4 rotation = glm::inverse(glm::lookAt(currentPos, start, glm::vec3(0, 1, 0)));
            rotation[3] = glm::vec4(0, 0, 0, 1);
            modelBeam = modelBeam * rotation;
        }

        modelBeam = glm::rotate(modelBeam, glm::radians(-90.0f), glm::vec3(1, 0, 0));
        modelBeam = glm::scale(modelBeam, glm::vec3(0.8f, 3.0f, 0.8f)); // Smaller bolts for fighters

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBeam));
        glm::mat3 normalMatrixBeam = glm::mat3(glm::inverseTranspose(view * modelBeam));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixBeam));

        glUniform1f(glGetUniformLocation(shader.shaderProgram, "tilingFactor"), 1.0f);

        redLaserBeam.Draw(shader);
    }
}

void renderISDLaser(gps::Shader shader, LaserShot& laser) {
    if (!laser.active || laser.targetShip == nullptr) return;

    shader.useShaderProgram();

    glm::vec3 start = laser.startPos;
    glm::vec3 target = laser.targetShip->position; // Dynamic target position

    // Calculate current tip of the beam
    glm::vec3 currentPos = start + (target - start) * laser.progress;

    // 1. LIGHTING (Green Light at tip)
    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(currentPos));
    glm::vec3 greenColor = glm::vec3(0.0f, 1.0f, 0.0f); // Bright Green
    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(greenColor));

    // 2. RENDER BEAM
    glm::mat4 modelBeam = glm::mat4(1.0f);
    modelBeam = glm::translate(modelBeam, currentPos);

    // Orientation Math (Look at start from current pos to align beam backwards)
    glm::vec3 direction = glm::normalize(start - target); // Inverted for LookAt

    // Safety check to prevent crash if start == target
    if (glm::length(target - start) > 0.1f) {
        glm::mat4 rotation = glm::inverse(glm::lookAt(currentPos, start, glm::vec3(0, 1, 0)));
        rotation[3] = glm::vec4(0, 0, 0, 1);
        modelBeam = modelBeam * rotation;
    }

    modelBeam = glm::rotate(modelBeam, glm::radians(-90.0f), glm::vec3(1, 0, 0));

    // Scale: Thinner than Death Star beam
    modelBeam = glm::scale(modelBeam, glm::vec3(1.5f, 4.0f, 1.5f));

    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBeam));
    glm::mat3 normalMatrixBeam = glm::mat3(glm::inverseTranspose(view * modelBeam));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixBeam));

    // Fix tiling
    glUniform1f(glGetUniformLocation(shader.shaderProgram, "tilingFactor"), 1.0f);

    laserBeam.Draw(shader);
}

void renderSuperlaser(gps::Shader shader) {
    // Only draw beam during Firing Stages (1 and 3)
    if (deathStarStage != 1 && deathStarStage != 3) return;

    shader.useShaderProgram();

    // 1. Determine Target based on Stage
    int targetIndex = (deathStarStage == 1) ? 1 : 2; // 1=Center, 2=Right

    glm::vec3 start = dsDishPos;
    glm::vec3 target = cruiserFleetPosition + cruisersOffsets[targetIndex];

    // 2. Calculate Current Position
    glm::vec3 currentPos = start + (target - start) * beamProgress;

    // 3. LIGHTING
    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(currentPos));
    glm::vec3 greenColor = glm::vec3(0.0f, 5.0f, 0.0f);
    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(greenColor));

    // 4. Draw Projectile
    glm::mat4 modelBeam = glm::mat4(1.0f);
    modelBeam = glm::translate(modelBeam, currentPos);

    glm::vec3 direction = glm::normalize(target - start);

    // Orientation logic
    if (glm::length(target - start) > 0.1f) {
        glm::mat4 rotation = glm::inverse(glm::lookAt(currentPos, start, glm::vec3(0, 1, 0)));
        rotation[3] = glm::vec4(0, 0, 0, 1);
        modelBeam = modelBeam * rotation;
    }

    modelBeam = glm::rotate(modelBeam, glm::radians(-90.0f), glm::vec3(1, 0, 0));
    modelBeam = glm::scale(modelBeam, glm::vec3(5.0f, 10.0f, 5.0f));

    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBeam));
    glm::mat3 normalMatrixBeam = glm::mat3(glm::inverseTranspose(view * modelBeam));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixBeam));
    glUniform1f(glGetUniformLocation(shader.shaderProgram, "tilingFactor"), 1.0f);

    laserBeam.Draw(shader);
}


void initOpenGLWindow() {
    myWindow.Create(1024, 768, "OpenGL Starwars Project");
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void setWindowCallbacks() {
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
}

void initSkybox()
{
    std::vector<const GLchar*> faces;
    faces.push_back("skybox/space_right1.tga");
    faces.push_back("skybox/space_left2.tga");
    faces.push_back("skybox/space_top3.tga");
    faces.push_back("skybox/space_bottom4.tga");
    faces.push_back("skybox/space_front5.tga");
    faces.push_back("skybox/space_back6.tga");
    mySkyBox.Load(faces);
}

void initOpenGLState() {
    glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_DEPTH_TEST); // enable depth-testing
    glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
    glEnable(GL_CULL_FACE); // cull face
    glCullFace(GL_BACK); // cull back face
    glFrontFace(GL_CCW); // GL_CCW for counter clock-wise
}

void initModels() {

    //Empire
    isd1.LoadModel("models/isd2/Imperial-Class-StarDestroyer.obj");
    deathStar.LoadModel("models/ds4/death_star_ii.obj");

    //Rebel Aliance
    xwing.LoadModel("models/xwing4/x-wing.obj");
    awing.LoadModel("models/awing/A-Wing.obj");
    cruiser.LoadModel("models/cruiser/cruiser.obj");
    laserBeam.LoadModel("models/beam2/beam.obj");
    redLaserBeam.LoadModel("models/beam/beam.obj");
    explosion.LoadModel("models/explosion/source/explosion.obj");
    //Skybox
    initSkybox();
}

void initExplosionEffects() {
    // 1. Flat quad for the expanding Star Wars shockwave ring
    float shockwaveVertices[] = {
        // pos (x, y, z)         // uv [-1, 1]
        -1.0f, 0.0f, -1.0f,     -1.0f, -1.0f,
         1.0f, 0.0f, -1.0f,      1.0f, -1.0f,
         1.0f, 0.0f,  1.0f,      1.0f,  1.0f,

        -1.0f, 0.0f, -1.0f,     -1.0f, -1.0f,
         1.0f, 0.0f,  1.0f,      1.0f,  1.0f,
        -1.0f, 0.0f,  1.0f,     -1.0f,  1.0f
    };

    glGenVertexArrays(1, &shockwaveVAO);
    glGenBuffers(1, &shockwaveVBO);
    glBindVertexArray(shockwaveVAO);
    glBindBuffer(GL_ARRAY_BUFFER, shockwaveVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(shockwaveVertices), shockwaveVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glBindVertexArray(0);

    // 2. Instanced billboard quad for 3D explosion particles (sparks, smoke, debris)
    float quadVertices[] = {
        -0.5f, -0.5f,
         0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f,  0.5f
    };

    glGenVertexArrays(1, &particleVAO);
    glGenBuffers(1, &particleQuadVBO);
    glGenBuffers(1, &particleInstanceVBO);

    glBindVertexArray(particleVAO);

    glBindBuffer(GL_ARRAY_BUFFER, particleQuadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);

    glBindBuffer(GL_ARRAY_BUFFER, particleInstanceVBO);
    glBufferData(GL_ARRAY_BUFFER, MAX_EXPLOSION_PARTICLES * sizeof(ParticleInstanceGPU), nullptr, GL_STREAM_DRAW);

    // Instance attributes
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, pos));
    glVertexAttribDivisor(1, 1);

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, size));
    glVertexAttribDivisor(2, 1);

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, color));
    glVertexAttribDivisor(3, 1);

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, type));
    glVertexAttribDivisor(4, 1);

    glEnableVertexAttribArray(5);
    glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, sizeof(ParticleInstanceGPU), (void*)offsetof(ParticleInstanceGPU, rotation));
    glVertexAttribDivisor(5, 1);

    glBindVertexArray(0);
}

void initShaders() {
    myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag");
    skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
    explosionShader.loadShader("shaders/explosion.vert", "shaders/explosion.frag");
    shockwaveShader.loadShader("shaders/shockwave.vert", "shaders/shockwave.frag");
    particleShader.loadShader("shaders/particle.vert", "shaders/particle.frag");
    initExplosionEffects();
    skyboxShader.useShaderProgram();
}

void initUniforms() {
    myBasicShader.useShaderProgram();

    // create model matrix 
    model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

    // get view matrix for current camera
    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    // send view matrix to shader
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    // compute normal matrix 
    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

    // create projection matrix
    projection = glm::perspective(glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f, 10000.0f);
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    // send projection matrix to shader
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    //set the light direction (direction towards the light)
    lightDir = glm::normalize(lightPosition);
    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    // send light dir to shader
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    //set light color
    lightColor = glm::vec3(1.0f, 1.0f, 1.0f); //white light
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    // send light color to shader
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    fogInitLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogInit");
    glUniform1i(fogInitLoc, fogInit);
}

void renderXWings(gps::Shader shader) {
    shader.useShaderProgram();

    for (const auto& ship : xWings) {
        glm::mat4 modelX = glm::mat4(1.0f);

        // Position
        modelX = glm::translate(modelX, ship.position);

        // Rotation (Order: Yaw -> Pitch -> Roll)
        modelX = glm::rotate(modelX, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        modelX = glm::rotate(modelX, ship.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        modelX = glm::rotate(modelX, ship.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        modelX = glm::rotate(modelX, ship.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelX));
        glm::mat3 normalMatrixX = glm::mat3(glm::inverseTranspose(view * modelX));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixX));
        xwing.Draw(shader);
    }
}

void renderAWings(gps::Shader shader) {
    shader.useShaderProgram();

    for (const auto& ship : aWings) {
        glm::mat4 modelA = glm::mat4(1.0f);

        modelA = glm::translate(modelA, ship.position);
        modelA = glm::rotate(modelA, ship.rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
        modelA = glm::rotate(modelA, ship.rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
        modelA = glm::rotate(modelA, ship.rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
        modelA = glm::scale(modelA, glm::vec3(0.4f));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelA));
        glm::mat3 normalMatrixA = glm::mat3(glm::inverseTranspose(view * modelA));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixA));
        awing.Draw(shader);
    }
}

void renderCruisers(gps::Shader shader) {
    shader.useShaderProgram();

    for (int i = 0; i < 3; i++) {

        if (isCruiserDestroyed[i]) continue;

        glm::mat4 modelM = glm::mat4(1.0f);
        modelM = glm::translate(modelM, cruiserFleetPosition + cruisersOffsets[i]);
        modelM = glm::scale(modelM, glm::vec3(0.05f));
        modelM = glm::rotate(modelM, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelM));
        glm::mat3 normalMatrixM = glm::mat3(glm::inverseTranspose(view * modelM));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixM));
        cruiser.Draw(shader);
    }
}

void renderISD1(gps::Shader shader) {
    shader.useShaderProgram();

    for (int i = 0; i < 7; i++) {
        glm::mat4 isdModel = glm::mat4(1.0f);

        isdModel = glm::translate(isdModel, ImperialFleetPosition + isdOffsets[i]);

        isdModel = glm::scale(isdModel, glm::vec3(0.05f));
        isdModel = glm::rotate(isdModel, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(isdModel));

        glm::mat3 isdNormalMatrix = glm::mat3(glm::inverseTranspose(view * isdModel));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(isdNormalMatrix));

        isd1.Draw(shader);
    }
}

void renderDeathStar(gps::Shader shader) {
    shader.useShaderProgram();

    glm::mat4 modelDS = glm::mat4(1.0f);

    // Position
    modelDS = glm::translate(modelDS, glm::vec3(0.0f, 50.0f, -800.0f));

    // Rotation
    modelDS = glm::rotate(modelDS, glm::radians(-70.0f + (angle / 10.0f)), glm::vec3(0.0f, 1.0f, 0.0f));

    // Send uniforms
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelDS));

    glm::mat3 normalMatrixDS = glm::mat3(glm::inverseTranspose(view * modelDS));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrixDS));

    deathStar.Draw(shader);
}

void updateScenePointLight(gps::Shader shader) {
    shader.useShaderProgram();

    glm::vec3 activeLightPos(0.0f);
    glm::vec3 activeLightCol(0.0f);

    // Priority 1: Active cruiser explosion flash (illuminates surrounding ships in the same frame!)
    for (int i = 0; i < 3; i++) {
        if (cruiserExplosions[i].active && explosionTimers[i] > 0.001f && explosionTimers[i] < 1.0f) {
            float t = explosionTimers[i];
            // Sharp blinding flash at detonation with flickering ember decay
            float flicker = 0.9f + 0.1f * sinf(explosionSimTime * 42.0f + (float)i * 2.1f);
            float intensity = powf(1.0f - t, 2.1f) * 18.0f * flicker;
            activeLightPos = cruiserExplosions[i].origin;
            activeLightCol = glm::vec3(1.0f, 0.52f, 0.14f) * intensity;
            break;
        }
    }

    // Priority 2: Active Death Star superlaser tip
    if (glm::length(activeLightCol) <= 0.001f && (deathStarStage == 1 || deathStarStage == 3)) {
        int targetIndex = (deathStarStage == 1) ? 1 : 2;
        glm::vec3 start = dsDishPos;
        glm::vec3 target = cruiserFleetPosition + cruisersOffsets[targetIndex];
        activeLightPos = start + (target - start) * beamProgress;
        activeLightCol = glm::vec3(0.0f, 5.0f, 0.0f);
    }

    // Priority 3: Active ISD laser
    if (glm::length(activeLightCol) <= 0.001f) {
        for (int i = 0; i < 7; i++) {
            if (isdLasers[i].active && isdLasers[i].targetShip != nullptr) {
                activeLightPos = isdLasers[i].startPos + (isdLasers[i].targetShip->position - isdLasers[i].startPos) * isdLasers[i].progress;
                activeLightCol = glm::vec3(0.0f, 1.0f, 0.0f);
                break;
            }
        }
    }

    // Priority 4: Active Rebel laser
    if (glm::length(activeLightCol) <= 0.001f) {
        for (const auto& laser : rebelLasers) {
            if (laser.active) {
                glm::vec3 target = ImperialFleetPosition + isdOffsets[laser.targetISDIndex] + glm::vec3(0.0f, 10.0f, 50.0f);
                activeLightPos = laser.startPos + (target - laser.startPos) * laser.progress;
                activeLightCol = glm::vec3(5.0f, 0.0f, 0.0f);
                break;
            }
        }
    }

    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(activeLightPos));
    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(activeLightCol));
}

void renderExplosionParticles(const glm::mat4& renderView) {
    if (explosionParticles.empty() || particleVAO == 0) return;

    std::vector<ParticleInstanceGPU> alphaBatch; // Debris + fire/smoke puffs
    std::vector<ParticleInstanceGPU> sparkBatch; // Additive glowing sparks
    alphaBatch.reserve(explosionParticles.size());
    sparkBatch.reserve(explosionParticles.size());

    for (const auto& p : explosionParticles) {
        float t = glm::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        ParticleInstanceGPU inst;
        inst.pos = p.pos;
        inst.size = glm::mix(p.startSize, p.endSize, powf(t, 0.7f));
        inst.type = (float)p.type;
        inst.rotation = p.rotation;

        if (p.type == 0) {
            // White-yellow spark cooling to orange ember
            glm::vec3 col = glm::mix(glm::vec3(1.6f, 1.25f, 0.55f), glm::vec3(1.1f, 0.25f, 0.02f), t);
            float alpha = powf(1.0f - t, 1.3f);
            inst.color = glm::vec4(col, alpha);
            sparkBatch.push_back(inst);
        }
        else if (p.type == 1) {
            // Billowing fiery cloud cooling into dark smoke
            glm::vec3 col = glm::mix(glm::vec3(1.25f, 0.48f, 0.06f), glm::vec3(0.06f, 0.055f, 0.06f), glm::smoothstep(0.0f, 0.55f, t));
            float fadeIn = glm::smoothstep(0.0f, 0.12f, t);
            float fadeOut = 1.0f - glm::smoothstep(0.35f, 1.0f, t);
            inst.color = glm::vec4(col, fadeIn * fadeOut * 0.65f);
            alphaBatch.push_back(inst);
        }
        else {
            // Spinning dark hull debris chunk; alpha encodes edge glow heat & fade
            float fadeOut = 1.0f - glm::smoothstep(0.75f, 1.0f, t);
            inst.color = glm::vec4(0.18f, 0.17f, 0.18f, fadeOut);
            alphaBatch.push_back(inst);
        }
    }

    particleShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(particleShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(renderView));
    glUniformMatrix4fv(glGetUniformLocation(particleShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glBindVertexArray(particleVAO);

    // 1. Alpha-blended smoke puffs and hull debris
    if (!alphaBatch.empty()) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glBindBuffer(GL_ARRAY_BUFFER, particleInstanceVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, alphaBatch.size() * sizeof(ParticleInstanceGPU), alphaBatch.data());
        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, (GLsizei)alphaBatch.size());
    }

    // 2. Additive bright sparks & embers
    if (!sparkBatch.empty()) {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glBindBuffer(GL_ARRAY_BUFFER, particleInstanceVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sparkBatch.size() * sizeof(ParticleInstanceGPU), sparkBatch.data());
        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, (GLsizei)sparkBatch.size());
    }

    glBindVertexArray(0);
}

void renderExplosion(const glm::mat4& renderView) {
    bool anyActive = !explosionParticles.empty();
    for (int i = 0; i < 3; i++) {
        if (cruiserExplosions[i].active && explosionTimers[i] > 0.001f && explosionTimers[i] < 1.0f) {
            anyActive = true;
            break;
        }
    }
    if (!anyActive) return;

    // Enable alpha blending and disable depth writes for volumetric/additive effects
    glEnable(GL_BLEND);
    glDepthMask(GL_FALSE);

    // 1. Multi-layered GPU-displaced procedural fireballs using existing explosion.obj
    explosionShader.useShaderProgram();
    GLint expModelLoc = glGetUniformLocation(explosionShader.shaderProgram, "model");
    GLint expViewLoc = glGetUniformLocation(explosionShader.shaderProgram, "view");
    GLint expProjLoc = glGetUniformLocation(explosionShader.shaderProgram, "projection");
    GLint expProgLoc = glGetUniformLocation(explosionShader.shaderProgram, "uProgress");
    GLint expTimeLoc = glGetUniformLocation(explosionShader.shaderProgram, "uTime");
    GLint expSeedLoc = glGetUniformLocation(explosionShader.shaderProgram, "uSeed");
    GLint expIntLoc = glGetUniformLocation(explosionShader.shaderProgram, "uIntensity");
    GLint expFogLoc = glGetUniformLocation(explosionShader.shaderProgram, "fogInit");

    glUniformMatrix4fv(expViewLoc, 1, GL_FALSE, glm::value_ptr(renderView));
    glUniformMatrix4fv(expProjLoc, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform1f(expTimeLoc, explosionSimTime);
    glUniform1i(expFogLoc, fogInit);

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (int i = 0; i < 3; i++) {
        if (!cruiserExplosions[i].active) continue;
        float tGlobal = explosionTimers[i];
        if (tGlobal <= 0.001f || tGlobal >= 1.0f) continue;

        const CruiserExplosion& exp = cruiserExplosions[i];
        for (const auto& sb : exp.subBlasts) {
            float localT = (tGlobal - sb.delay) / sb.duration;
            if (localT <= 0.0f || localT >= 1.0f) continue;

            // Ease-out expansion: violent initial burst that slows as it billows
            float easeOut = 1.0f - powf(1.0f - localT, 3.0f);
            float currentScale = 2.0f + easeOut * sb.maxScale;

            glm::mat4 modelExp = glm::mat4(1.0f);
            modelExp = glm::translate(modelExp, exp.origin + sb.localOffset);
            modelExp = glm::rotate(modelExp, sb.initialAngle + explosionSimTime * sb.rotSpeed, sb.rotAxis);
            modelExp = glm::scale(modelExp, glm::vec3(currentScale));

            glUniformMatrix4fv(expModelLoc, 1, GL_FALSE, glm::value_ptr(modelExp));
            glUniform1f(expProgLoc, localT);
            glUniform1f(expSeedLoc, sb.seed);
            glUniform1f(expIntLoc, sb.intensity);

            explosion.Draw(explosionShader);
        }
    }

    // 2. Expanding Star Wars shockwave ring (additive, double-sided)
    glDisable(GL_CULL_FACE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    shockwaveShader.useShaderProgram();
    GLint swModelLoc = glGetUniformLocation(shockwaveShader.shaderProgram, "model");
    GLint swViewLoc = glGetUniformLocation(shockwaveShader.shaderProgram, "view");
    GLint swProjLoc = glGetUniformLocation(shockwaveShader.shaderProgram, "projection");
    GLint swProgLoc = glGetUniformLocation(shockwaveShader.shaderProgram, "uProgress");
    GLint swSeedLoc = glGetUniformLocation(shockwaveShader.shaderProgram, "uSeed");

    glUniformMatrix4fv(swViewLoc, 1, GL_FALSE, glm::value_ptr(renderView));
    glUniformMatrix4fv(swProjLoc, 1, GL_FALSE, glm::value_ptr(projection));

    glBindVertexArray(shockwaveVAO);
    for (int i = 0; i < 3; i++) {
        if (!cruiserExplosions[i].active) continue;
        float tGlobal = explosionTimers[i];
        if (tGlobal <= 0.001f || tGlobal >= 0.85f) continue;

        float swT = tGlobal / 0.85f;
        float swEase = 1.0f - powf(1.0f - swT, 2.4f);
        float ringRadius = 10.0f + swEase * 165.0f;

        const CruiserExplosion& exp = cruiserExplosions[i];
        glm::mat4 modelSW = glm::mat4(1.0f);
        modelSW = glm::translate(modelSW, exp.origin);
        modelSW = glm::rotate(modelSW, exp.shockwaveTilt.x, glm::vec3(1.0f, 0.0f, 0.0f));
        modelSW = glm::rotate(modelSW, exp.shockwaveTilt.y, glm::vec3(0.0f, 1.0f, 0.0f));
        modelSW = glm::rotate(modelSW, exp.shockwaveTilt.z, glm::vec3(0.0f, 0.0f, 1.0f));
        modelSW = glm::scale(modelSW, glm::vec3(ringRadius, 1.0f, ringRadius));

        glUniformMatrix4fv(swModelLoc, 1, GL_FALSE, glm::value_ptr(modelSW));
        glUniform1f(swProgLoc, swT);
        glUniform1f(swSeedLoc, exp.shockwaveSeed);

        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    glBindVertexArray(0);

    // 3. 3D Particles: sparks, fire/smoke puffs, and hull debris
    renderExplosionParticles(renderView);

    // Restore OpenGL pipeline state cleanly for subsequent frames
    glEnable(GL_CULL_FACE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Optional subtle camera shake during detonation (does not mutate myCamera state)
    glm::mat4 renderView = view;
    if (cameraShakeTimer > 0.0f) {
        float shakeFactor = cameraShakeTimer / cameraShakeDuration;
        float strength = shakeFactor * shakeFactor * 2.2f;
        float t = (float)glfwGetTime() * 55.0f;
        glm::vec3 shakeOffset(
            sinf(t * 1.13f) * strength,
            cosf(t * 1.47f) * strength,
            0.0f
        );
        renderView = glm::translate(glm::mat4(1.0f), shakeOffset) * view;
    }

    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(renderView));

    // Set dynamic point light BEFORE rendering ships so explosions & lasers illuminate surrounding hulls
    updateScenePointLight(myBasicShader);

    // render the skybox
    mySkyBox.Draw(skyboxShader, renderView, projection);
    //Empire
    renderISD1(myBasicShader);
    renderDeathStar(myBasicShader);
    //Rebel Alliance
    renderXWings(myBasicShader);
    renderCruisers(myBasicShader);
    renderAWings(myBasicShader);
    renderSuperlaser(myBasicShader);
    for (int i = 0; i < 7; i++) {
        renderISDLaser(myBasicShader, isdLasers[i]);
    }
    renderRebelLasers(myBasicShader);
    // Render transparent explosions, shockwaves & particles last over the opaque scene
    renderExplosion(renderView);
}

void cleanup() {
    if (shockwaveVAO) glDeleteVertexArrays(1, &shockwaveVAO);
    if (shockwaveVBO) glDeleteBuffers(1, &shockwaveVBO);
    if (particleVAO) glDeleteVertexArrays(1, &particleVAO);
    if (particleQuadVBO) glDeleteBuffers(1, &particleQuadVBO);
    if (particleInstanceVBO) glDeleteBuffers(1, &particleInstanceVBO);
    myWindow.Delete();
    //cleanup code for your own data
}

int main(int argc, const char* argv[])
{
    bool firstMouse = true;
    try {
        initOpenGLWindow();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
    initModels();
    initShaders();
    initUniforms();
    setWindowCallbacks();

    glCheckError();
    // application loop
    while (!glfwWindowShouldClose(myWindow.getWindow())) {
        processMovement();
        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(myWindow.getWindow());

        glCheckError();
    }

    cleanup();

    return EXIT_SUCCESS;
}