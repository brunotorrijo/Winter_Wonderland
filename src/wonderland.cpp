#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/string_cast.hpp>

// GLTF model loader
#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <tiny_gltf.h>
#undef TINYGLTF_IMPLEMENTATION
#undef STB_IMAGE_IMPLEMENTATION
#undef STB_IMAGE_WRITE_IMPLEMENTATION

#include <render/shader.h>
#include "render/TextureLoader.h"

#include <vector>
#include <iostream>
#include <iomanip>
#define _USE_MATH_DEFINES
#include <cmath>

#include "perlin_noise.h"

//SHADOW MAPPING GLOBALS
GLuint shadowFBO = 0;
GLuint shadowDepthTex = 0;
int shadowMapWidth = 4096;
int shadowMapHeight = 4096;
static glm::mat4 depthMVP;

void createShadowMapFBO() {
    glGenFramebuffers(1, &shadowFBO);
    
    glGenTextures(1, &shadowDepthTex);
    glBindTexture(GL_TEXTURE_2D, shadowDepthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32, 
                 shadowMapWidth, shadowMapHeight, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowDepthTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cout << "Shadow Framebuffer not complete!" << std::endl;
        
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

#define BUFFER_OFFSET(i) ((char *)NULL + (i))

static GLFWwindow *window;
static int windowWidth = 1024;
static int windowHeight = 768;

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode);

// camera
static glm::vec3 eye_center(0.0f, 100.0f, 300.0f);
static glm::vec3 lookat(0.0f, 100.0f, 0.0f);
static glm::vec3 up(0.0f, 1.0f, 0.0f);
static float FoV = 45.0f;
static float zNear = 10.0f; // adjusted for closer viewing, used to clip close objects
static float zFar = 5000.0f; // increased a lot for infinite scene, that way we are able to view further

// camera control
static glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
static float yaw = -90.0f;
static float pitch = 0.0f;
static float lastX = windowWidth / 2.0f;
static float lastY = windowHeight / 2.0f;
static bool firstMouse = true;
static float cameraSpeed = 100.0f;
static float sensitivity = 0.1f; 

// lighting (directional moonlight)
static glm::vec3 lightIntensity(0.3f, 0.3f, 0.35f); // soft moonlight
static glm::vec3 lightPosition(500.0f, 400.0f, 500.0f); // direction towards light

// animation 
static bool playAnimation = true;
static float playbackSpeed = 2.0f;

// character state
static glm::vec3 charPosition(0.0f, 500.0f, 0.0f);
static float cameraYaw = 0.0f; // camera rotation around Y axis
static float cameraPitch = 20.0f; // camera rotation around X axis
static float modelYaw = 0.0f;  // character rotation around Y axis
static float charSpeed = 300.0f; // units per second

static PerlinNoise perlin;

// Value Noise Implementation
#include "world/Skybox.h"
#include "utils/TerrainUtils.h"

// shadow mapping globals


#include "world/Ground.h"
#include "world/Forest.h"
#include "world/Cabin.h"
#include "world/Bird.h"
#include "world/Bot.h"
#include "world/Skybox.h"
#include "world/SnowSystem.h"

Bird bird;
Bot bot;
SnowSystem snowSystem;
bool useBot = false; 

// COLLISION LOGIC
// Replicating procedural logic from forest.h to detect objects
// Local getGroundHeight for collision
float hash(float n) { return TerrainUtils::hash(n); }

float getCollisionGroundHeight(float x, float z) {
    return TerrainUtils::getGroundHeight(x, z);
}

bool checkCollision(glm::vec3 pos) {
    float gridSize = 500.0f; 
    float px = floor(pos.x / gridSize); 
    float pz = floor(pos.z / gridSize);
    
    float groundY = getCollisionGroundHeight(pos.x, pos.z);

    for (int x = -1; x <= 1; x++) {
        for (int z = -1; z <= 1; z++) {
            float gx = px + x; 
            float gz = pz + z;
            float seed = gx * 12.9898f + gz * 78.233f;

            // check cabins
             if (hash(seed * 1.5f) > 0.80f) { 
                int houseCount = 3 + (int)(hash(seed + 0.1f) * 3.0f); 
                for(int k=0; k<houseCount; k++) {
                    float r = hash(seed + k * 20.2f);
                    float angle = (float)k / houseCount * 6.28318f + hash(seed) * 3.0f;
                    float radius = 250.0f + hash(r)*100.0f; 
                    float ox = cos(angle) * radius; 
                    float oz = sin(angle) * radius;
                    float tx = gx * gridSize + gridSize * 0.5f + ox; 
                    float tz = gz * gridSize + gridSize * 0.5f + oz;
                    float ty = getCollisionGroundHeight(tx, tz);

                    // height check for cabin
                    // cabin base height ~30. scaled by 5 = 150.
                
                    if (pos.y > ty + 160.0f) continue;

                    // collision circle for cabin
                    float dist = glm::distance(glm::vec2(pos.x, pos.z), glm::vec2(tx, tz));
                    if (dist < 80.0f) { // impact radius for cabin
                         return true;
                    }
                }
             } else {
                 // check trees
                 int cells = 10;
                 float cellSize = gridSize / cells;
                 
                 for(int cx=0; cx<cells; cx++) {
                    for(int cz=0; cz<cells; cz++) {
                        float r = hash(seed + cx * 3.1f + cz * 7.4f);
                        if(r > 0.8f) { // 20% density
                             float ox = (cx + hash(r+1)*0.8f) * cellSize;
                             float oz = (cz + hash(r+2)*0.8f) * cellSize;
                             float tx = gx * gridSize + ox;
                             float tz = gz * gridSize + oz;
                             float ty = getCollisionGroundHeight(tx, tz);
                             
                             // height check for tree
                             // tree scale 50.0f. 
                             if (pos.y > ty + 80.0f) continue; // flying over it

                             // collision circle for tree
                             float dist = glm::distance(glm::vec2(pos.x, pos.z), glm::vec2(tx, tz));
                             if (dist < 20.0f) { // impact radius for tree
                                 return true; 
                             }
                        }
                    }
                 }
             }
        }
    }
    return false;
}

void processInput(GLFWwindow *window, float deltaTime) {
    if (useBot) {
        // BOT CONTROLS (WASD
        bool pressedW = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
        bool pressedS = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
        bool pressedA = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
        bool pressedD = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;

        bool moveForward = false;
        
        if (pressedW || pressedS || pressedA || pressedD) {
            moveForward = true;
            
            // Calculate Input Angle (0 = Forward/Up, 90 = Right, etc relative to camera)
            // W = 0, S = 180, A = 90, D = -90
            
            float inputX = 0.0f;
            float inputZ = 0.0f;
            
            if (pressedW) inputZ += 1.0f; // Forward
            if (pressedS) inputZ -= 1.0f; // Backward
            if (pressedA) inputX += 1.0f; // Left 
            if (pressedD) inputX -= 1.0f; // Right
            
            if (inputX != 0.0f || inputZ != 0.0f) {
                // atan2(x, z) gives angle from Z axis
                float angle = glm::degrees(atan2(inputX, inputZ));
                

                // W (0,1) -> atan2(0,1) = 0. Yaw = Cam+180. Correct.
                // A (1,0) -> atan2(1,0) = 90. Yaw = Cam+180+90. (Turns Left relative to Cam)
                // D (-1,0) -> atan2(-1,0) = -90. Yaw = Cam+180-90. (Turns Right)
                // S (0,-1) -> atan2(0,-1) = 180. Yaw = Cam+360. Correct.
                
                modelYaw = cameraYaw + 180.0f + angle;
            }
        }
        
        bot.position = charPosition;
        bot.yaw = modelYaw;
        bot.speed = 300.0f; 

        // always pass "moveForward" if any key is pressed, because i changed 
        // the bot to looking the way he wants to move instead of strafing.
        // no strafing needed.
        bot.update(deltaTime, moveForward, false, false, false);

        // Sync back global state
        charPosition = bot.position;
        modelYaw = bot.yaw;
        pitch = 0.0f; // bot doesn't pitch (up/down rotation), only bird

    } else {
        // BIRD CONTROLS (FLIGHT)
        float velocity = charSpeed * deltaTime;
        
        // movement direction is relative to camera
        glm::vec3 forward;
        forward.x = sin(glm::radians(cameraYaw));
        forward.y = 0.0f;
        forward.z = cos(glm::radians(cameraYaw));
        forward = glm::normalize(forward);

        // flight control
        float rotationSpeed = 40.0f * deltaTime;
        float flightSpeed = 500.0f * deltaTime; 

        // W/S - Pitch (Tilt Nose Up/Down)
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            pitch -= rotationSpeed; 
        }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            pitch += rotationSpeed;
        }
        
        // Clamp pitch
        if (pitch > 80.0f) pitch = 80.0f;
        if (pitch < -80.0f) pitch = -80.0f;

        // A/D - Yaw (Turn Left/Right)
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            modelYaw += rotationSpeed;
        }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            modelYaw -= rotationSpeed;
        }

        bool isFlying = false;

        // calculate forward vector based on yaw and pitch
        glm::vec3 front;
        front.x = sin(glm::radians(modelYaw)) * cos(glm::radians(pitch));
        front.y = -sin(glm::radians(pitch)); // pitch up = +Y
        front.z = cos(glm::radians(modelYaw)) * cos(glm::radians(pitch));
        front = glm::normalize(front);
        
        glm::vec3 nextPos = charPosition;

        // SPACE = fly forward
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
             nextPos += front * flightSpeed;
             isFlying = true;
        }
        
        // LEFT SHIFT = fly backward / brake, not realistic but helps traverse the world, goofy looking bird
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) {
             nextPos -= front * flightSpeed; // move backward
             isFlying = true;
        }
        
         // check collision before applying
        if (!checkCollision(nextPos)) {
            charPosition = nextPos;
        } else {
            // simple stop on collision, could apply a "bump" animation later if i have time
        }
        
        playAnimation = true;
        

    }
}

static void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; 
    lastX = xpos;
    lastY = ypos;

    xoffset *= sensitivity;
    yoffset *= sensitivity;

    cameraYaw -= xoffset; 
    cameraPitch += yoffset;

    // Clamp camera pitch
    if (cameraPitch > 89.0f) cameraPitch = 89.0f;
    if (cameraPitch < -89.0f) cameraPitch = -89.0f;
} 

#define GLFW_EXPOSE_NATIVE_WIN32
#define GLFW_EXPOSE_NATIVE_WGL
#include <GLFW/glfw3native.h>
#include <windows.h>

int main(void)
{
	// Initialise GLFW
	if (!glfwInit())
	{
		std::cerr << "Failed to initialize GLFW." << std::endl;
		return -1;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // For MacOS
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // create a standard resizable window
    glfwWindowHint(GLFW_RESIZABLE, GL_TRUE);
    glfwWindowHint(GLFW_DECORATED, GL_TRUE);
    
	windowWidth = 1280;
	windowHeight = 720;
	window = glfwCreateWindow(windowWidth, windowHeight, "Winter Wonderland", NULL, NULL);
	if (window == NULL)
	{
		std::cerr << "Failed to open a GLFW window." << std::endl;
		glfwTerminate();
		return -1;
	}
	
    HWND hwnd = glfwGetWin32Window(window);
    ShowWindow(hwnd, SW_MAXIMIZE);
    
	glfwMakeContextCurrent(window);

	// ensure we can capture the escape key being pressed below
	glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
	glfwSetKeyCallback(window, key_callback);
	glfwSetCursorPosCallback(window, mouse_callback);
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	// Load OpenGL functions, gladLoadGL returns the loaded version, 0 on error.
	int version = gladLoadGL(glfwGetProcAddress);
	if (version == 0)
	{
		std::cerr << "Failed to initialize OpenGL context." << std::endl;
		return -1;
	}

	// Background
	glClearColor(0.8f, 0.8f, 0.9f, 1.0f);

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);

	//  3D character
	// Bird bird; // using global instance
	bird.initialize();
	bot.initialize(charPosition);

	// infinite ground
	Ground ground;
	ground.initialize();

	// infinite forest
	Forest forest;
	forest.initialize();

    // infinite cabins
    Cabin cabin;
    cabin.initialize();


    // procedural skybox
    Skybox skybox;
    skybox.initialize();
    snowSystem.initialize();

    // Load Kenney Atlas
    // Copied to src/textures/colormap.png 
    GLuint colormapID = loadTexture("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/textures/colormap.png");
    GLuint cabinWallID = loadTexture("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/textures/cabin_wall.png");
    GLuint cabinRoofID = loadTexture("C:/Users/btorr/OneDrive/Desktop/CS/Year_3/Trinity/CSU44052_ComputerGraphics/final/src/textures/cabin_roof.png");

    createShadowMapFBO();

	// Camera setup
    glm::mat4 viewMatrix, projectionMatrix;
	projectionMatrix = glm::perspective(glm::radians(FoV), (float)windowWidth / windowHeight, zNear, zFar);

	// Time and frame rate tracking
	static double lastTime = glfwGetTime();
	float time = 0.0f;			// Animation time 
	float fTime = 0.0f;			// Time for measuring fps
	unsigned long frames = 0;

	// MAIN LOOP
	do
	{
        // SHADOW PASS
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
        glViewport(0, 0, shadowMapWidth, shadowMapHeight);
        glClear(GL_DEPTH_BUFFER_BIT);
        
        // shadow camera (directional light from moon)
        // angled light position for visible shadows (like low moon on horizon), 
        // it was straight above before and didn't show many shadows
        glm::vec3 lightPos = glm::vec3(500.0f, 400.0f, 500.0f);
        glm::vec3 lightDir = glm::normalize(lightPos);
        glm::vec3 shadowCamPos = charPosition + lightDir * 1000.0f; 
        
        // orthographic projection for directional light
        // larger size = more coverage but lower shadow quality
        // for infinite world: always centered on player, so shadows follow, problem 
        // was when moving away the shadows would disappear, like in minecraft we want to track 
        // player movement to keep lighting and shadows cinstant
        float orthoSize = 3000.0f; // cover larger visible area
        glm::mat4 depthProjectionMatrix = glm::ortho(-orthoSize, orthoSize, -orthoSize, orthoSize, 1.0f, 8000.0f);
        glm::mat4 depthViewMatrix = glm::lookAt(shadowCamPos, charPosition, glm::vec3(0,1,0));
        depthMVP = depthProjectionMatrix * depthViewMatrix;
        
        // Render Shadows
        glCullFace(GL_FRONT);
        

        if (useBot) {
            bot.renderDepth(depthMVP);
        } else {
            glm::mat4 birdModel = glm::translate(glm::mat4(1.0f), charPosition);
            birdModel = glm::rotate(birdModel, glm::radians(modelYaw), glm::vec3(0, 1, 0));
            birdModel = glm::rotate(birdModel, glm::radians(pitch), glm::vec3(1, 0, 0));
            birdModel = glm::scale(birdModel, glm::vec3(10.0f));
            bird.renderDepth(depthMVP, birdModel);
        }
        
        ground.renderDepth(depthMVP, charPosition);
        forest.renderDepth(depthMVP, charPosition); 
        cabin.renderDepth(depthMVP, charPosition);  
        
        glCullFace(GL_BACK);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        
        // Reset Viewport
		int width, height;
		glfwGetFramebufferSize(window, &width, &height); 
		glViewport(0, 0, width, height); 
        
        // MAIN PASS
		// dark blue background (ignored if skybox covers everything, but good fallback)
		glClearColor(0.01f, 0.01f, 0.05f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		// Update states for animation
        double currentTime = glfwGetTime();
        float deltaTime = float(currentTime - lastTime);
		lastTime = currentTime;

		if (playAnimation) {
			time += deltaTime * playbackSpeed;
		} else {
			time = 0.0f;
		}
        if (!useBot) {
		    bird.update(time);
        }

		// width, height reused
		glfwGetFramebufferSize(window, &width, &height); // get current window size
		glViewport(0, 0, width, height);                 // tell OpenGL to use the full window
		projectionMatrix = glm::perspective(glm::radians(FoV), (float)width / height, zNear, zFar); // Update aspect ratio

		// Input
		processInput(window, deltaTime);
        
        // LIMITS
        // Ground Collision
        float groundHeight = TerrainUtils::getGroundHeight(charPosition.x, charPosition.z);
        // min height above ground (e.g., 20.0f radius buffer) to prevent clipping
        if (!useBot && charPosition.y < groundHeight + 50.0f) {
            charPosition.y = groundHeight + 50.0f;
        }

        // Max Height
        float maxHeight = 4000.0f; // can increase if i want the bird to fly higher
        if (charPosition.y > maxHeight) {
            charPosition.y = maxHeight;
        }

		// Camera Logic
        // independent from model orientation, controlled by mouse
        float camDist = 400.0f;
        
        glm::vec3 camOffset;
        // spherical coordinates conversion
        camOffset.x = camDist * cos(glm::radians(cameraPitch)) * sin(glm::radians(cameraYaw));
        camOffset.y = camDist * sin(glm::radians(cameraPitch));
        camOffset.z = camDist * cos(glm::radians(cameraPitch)) * cos(glm::radians(cameraYaw));

        // look at the bird/bot
        // if bot is active, look slightly higher (at head/chest)
        glm::vec3 pivotOffset = useBot ? glm::vec3(0.0f, 60.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 0.0f);
        lookat = charPosition + pivotOffset; 

        // eye is at LookAt + Offset (orbits around LookAt target)
        eye_center = lookat + camOffset;
        
        viewMatrix = glm::lookAt(eye_center, lookat, up);
		glm::mat4 vp = projectionMatrix * viewMatrix;
		
		// directional light (direction vector, not position)
        // using same direction as shadow camera for consistency
        static glm::vec3 lightDirection(500.0f, 400.0f, 500.0f); // direction towards light source
        static glm::vec3 lightIntensity(0.3f, 0.3f, 0.35f); // soft moonlight (reduced)
		static glm::vec3 ambientLight(0.08f, 0.08f, 0.12f); // dim ambient for night
		
		ground.render(vp, eye_center, ambientLight, shadowDepthTex, depthMVP);
		forest.render(vp, eye_center, colormapID, ambientLight, shadowDepthTex, depthMVP);
        cabin.render(vp, eye_center, cabinWallID, cabinRoofID, colormapID, ambientLight, shadowDepthTex, depthMVP);

        // Draw Skybox (Before snow so that snow appears on top)
        skybox.render(viewMatrix, projectionMatrix);

        // Draw Snow
        snowSystem.render(vp, eye_center, (float)glfwGetTime());

        // render active character
        if (useBot) {
            bot.render(viewMatrix, projectionMatrix, eye_center, ambientLight, shadowDepthTex, depthMVP);
        } else {
    		// render bird at charPosition with modelYaw and Pitch
    		// model = translate * rotateYaw * rotatePitch * scale
    		glm::mat4 model = glm::translate(glm::mat4(1.0f), charPosition);
    		model = glm::rotate(model, glm::radians(modelYaw), glm::vec3(0, 1, 0));
            model = glm::rotate(model, glm::radians(pitch), glm::vec3(1, 0, 0));
            model = glm::scale(model, glm::vec3(10.0f)); // Scale up the bird!
    		
    		glm::mat4 mvp = vp * model;
    		bird.render(mvp, model, eye_center, ambientLight, shadowDepthTex, depthMVP);
        }

        
        skybox.render(viewMatrix, projectionMatrix);

		// FPS tracking 
		frames++;
		fTime += deltaTime;
		if (fTime > 2.0f) {		
			float fps = frames / fTime;
			frames = 0;
			fTime = 0;
			
			std::stringstream stream;
			stream << std::fixed << std::setprecision(2) << "CSU44052 Computer Graphics Project: Winter Wonderland | Frames per second (FPS): " << fps;
			glfwSetWindowTitle(window, stream.str().c_str());
		}

		// Swap buffers
		glfwSwapBuffers(window);
		glfwPollEvents();

	} // check if the ESC key was pressed or the window was closed
	while (!glfwWindowShouldClose(window));

	// clean up
	bird.cleanup();
	ground.cleanup();
	forest.cleanup();
    cabin.cleanup();

	// close OpenGL window and terminate GLFW
	glfwTerminate();

	return 0;
}

static void key_callback(GLFWwindow *window, int key, int scancode, int action, int mode)
{
	if (key == GLFW_KEY_UP && action == GLFW_PRESS)
	{
		playbackSpeed += 1.0f;
		if (playbackSpeed > 10.0f) 
			playbackSpeed = 10.0f;
	}

	if (key == GLFW_KEY_DOWN && action == GLFW_PRESS)
	{
		playbackSpeed -= 1.0f;
		if (playbackSpeed < 1.0f) {
			playbackSpeed = 1.0f;
		}
	}

	if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
		playAnimation = !playAnimation;
	}

	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

    if (key == GLFW_KEY_G && action == GLFW_PRESS) {
        useBot = !useBot;
        
        if (useBot) {
        } else {
            // Switching to Bird
            pitch = 0.0f; // Reset pitch for bird?
        }
    }
}
