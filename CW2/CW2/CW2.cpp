#include <iostream>
#include <glad/glad.h>
//#include "glm/ext/vector_float3.hpp"
//#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <LearnOpenGL/shader_m.h>
#include <LearnOpenGL/model.h>
#include <GLFW/glfw3.h>
#include <PxPhysicsAPI.h>

using namespace std;
using namespace glm;
using namespace physx;

int width, height;

//VAO vertex attribute positions in correspondence to vertex attribute type
enum VAO_IDs { Triangles, Indices, Colours, Textures, NumVAOs = 2 };
//VAOs
GLuint VAOs[NumVAOs];

//Buffer types
enum Buffer_IDs { SignQuad, NumBuffers = 4 };
//Buffer objects
GLuint Buffers[NumBuffers];

//Transformations
//Relative position within world space
vec3 cameraPosition = vec3(0.0f, 0.0f, 3.0f);
//The direction of travel
vec3 cameraFront = vec3(0.0f, 0.0f, -1.0f);
//Up position within world space
vec3 cameraUp = vec3(0.0f, 1.0f, 0.0f);

//Camera sidways rotation
float cameraYaw = -90.0f;
//Camera vertical rotation
float cameraPitch = 0.0f;
//Determines if first entry of mouse into window
bool mouseFirstEntry = true;
//Positions of camera from given last frame
float cameraLastXPos = 800.0f / 2.0f;
float cameraLastYPos = 600.0f / 2.0f;

bool mouseActive = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

//Initialize at the beginning
bool initBackend(GLFWwindow*);
//Called on window resize
void framebuffer_size_callback(GLFWwindow*, int, int);
//Called on mouse movement
void mouse_callback(GLFWwindow*, double, double);
//Processes user input on a particular window
void ProcessUserInput(GLFWwindow*);
void SetMatrices(Shader&);

mat4 model, view, projection;

int main()
{
    width = 1280;
    height = 720;
    //Initialisation of GLFW
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    //Initialisation of 'GLFWwindow' object
    GLFWwindow* window = glfwCreateWindow(width, height, "Night Shift", NULL, NULL);

    if (!initBackend(window)) { return -1; }

    //Loading of shaders
    Shader Shaders("shaders/vertexShader.vert", "shaders/fragmentShader.frag");
    Shaders.use();

    Model Rock("assets/rock/Rock07-Base.obj");
    Model Museum("assets/museum/museum_collision.obj");

    //Projection matrix
    projection = perspective(radians(45.0f), (float)width / (float)height, 0.1f, 100.0f);

    //Quad Signature
    float vertices[] = {
        //Position              //Texture
        1.0f, 0.5f, 0.0f,       1.0f, 0.0f,     //top right
        1.0f, -0.5f, 0.0f,      1.0f, 1.0f,     //bottom right
        -1.0f, -0.5f, 0.0f,     0.0f, 1.0f,     //bottom left
        -1.0f, 0.5f, 0.0f,      0.0f, 0.0f      //top left
    };

    unsigned int indices[] = {
        0,3,1,
        1,3,2
    };

    glGenVertexArrays(NumVAOs, VAOs);   //Sets index of VAO
    glBindVertexArray(VAOs[0]);         //Binds VAO to a buffer
    glGenBuffers(NumBuffers, Buffers);  //Sets indexes of all required buffer objects

    glBindBuffer(GL_ARRAY_BUFFER, Buffers[Triangles]);                                  //Binds vertex object to array  buffer
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);          //Allocates buffer memory for the vertices of the 'Triangles' buffer
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Buffers[Indices]);                            //Binds vertex object to element arrray buffer
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);    //Allocates buffer memory for the vertices of the 'Indices' buffer

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);                       //Allocates vertex attribute memory for vertex shader
    glEnableVertexAttribArray(0);                                                                       //Index of vertex attribute for vertex shader
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));       //Allocates vertex attribute memory for vertex shader
    glEnableVertexAttribArray(2);                                                                       //Index of vertex attribute for vertex shader

    //Unbinding
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    //Texture
    glGenTextures(4, Buffers);
    glBindTexture(GL_TEXTURE_2D, Buffers[SignQuad]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    int texWidth, texHeight, colourChannels;
    unsigned char* data = stbi_load("assets/signature/signature_placard.png", &texWidth, &texHeight, &colourChannels, 0);
    if (data) {
        GLenum format = (colourChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, texWidth, texHeight, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
    }
    else {
        cout << "Texture failed to load." << endl;
        return -1;
    }

    //Render loop
    while (!glfwWindowShouldClose(window))
    {
        //Time
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        //Input
        ProcessUserInput(window); //Takes user input

        //Rendering
        glClearColor(0.25f, 0.0f, 1.0f, 1.0f); //Colour to display on cleared window
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); //Clears the colour buffer

        glEnable(GL_CULL_FACE); //Discards all back-facing triangles
        glEnable(GL_DEPTH_TEST);

        //Transformations
        view = lookAt(cameraPosition, cameraPosition + cameraFront, cameraUp); //Sets the position of the viewer, the movement direction in relation to it & the world up direction
        
        //Model matrix
        model = mat4(1.0f);
        //Scaling to zoom in
        model = scale(model, vec3(0.025f, 0.025f, 0.025f));
        //Looking straight forward
        model = rotate(model, radians(0.0f), vec3(1.0f, 0.0f, 0.0f));
        //Elevation to look upon terrain
        model = translate(model, vec3(0.0f, -2.f, -1.5f));

        //Drawing
        SetMatrices(Shaders);
        Rock.Draw(Shaders);
        //model = scale(model, vec3(0.025f, 0.025f, 0.025f));
        model = translate(model, vec3(0.0f, -40.f, -1.5f));
        SetMatrices(Shaders);
        Rock.Draw(Shaders);

        //Museum
        model = mat4(1.0f);
        SetMatrices(Shaders);
        Museum.Draw(Shaders);

        //Quad
        //model = mat4(1.0f);
        model = translate(model, vec3(0.0f, 0.0f, 1.f));
        SetMatrices(Shaders);
        glBindTexture(GL_TEXTURE_2D, Buffers[SignQuad]);
        glBindVertexArray(VAOs[0]);                             //Bind buffer object to render
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);    //Render buffer object
        model = rotate(model, radians(180.0f), vec3(0.0f, 1.0f, 0.0f));
        SetMatrices(Shaders);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);    //Render buffer object
        glBindVertexArray(0);                                   //Unbinding

        //Refreshing
        glfwSwapBuffers(window); //Swaps the colour buffer
        glfwPollEvents(); //Queries all GLFW events
    }

    //Safely terminates GLFW
    glfwTerminate();

    return 0;
}

//use for initialize SDL
bool initBackend(GLFWwindow* window) {

    //Checks if window has been successfully instantiated
    if (window == NULL)
    {
        cout << "GLFW Window did not instantiate\n";
        glfwTerminate();
        return 0;
    }

    //Sets cursor to automatically bind to window & hides cursor pointer
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    //Binds OpenGL to window
    glfwMakeContextCurrent(window);

    //Initialisation of GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "GLAD failed to initialise\n";
        return 0;
    }

    //Sets the viewport size within the window to match the window size of 1280x720
    glViewport(0, 0, width, height);

    //Sets the framebuffer_size_callback() function as the callback for the window resizing event
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    //Sets the mouse_callback() function as the callback for the mouse movement event
    glfwSetCursorPosCallback(window, mouse_callback);
    
    return 1;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    //Resizes window based on contemporary width & height values
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (mouseActive) {
        //Initially no last positions, so sets last positions to current positions
        if (mouseFirstEntry)
        {
            cameraLastXPos = (float)xpos;
            cameraLastYPos = (float)ypos;
            mouseFirstEntry = false;
        }

        //Sets values for change in position since last frame to current frame
        float xOffset = (float)xpos - cameraLastXPos;
        float yOffset = cameraLastYPos - (float)ypos;

        //Sets last positions to current positions for next frame
        cameraLastXPos = (float)xpos;
        cameraLastYPos = (float)ypos;

        //Moderates the change in position based on sensitivity value
        const float sensitivity = 0.025f;
        xOffset *= sensitivity;
        yOffset *= sensitivity;

        //Adjusts yaw & pitch values against changes in positions
        cameraYaw += xOffset;
        cameraPitch += yOffset;
    }

    //Prevents turning up & down beyond 90 degrees to look backwards
    if (cameraPitch > 89.0f)
    {
        cameraPitch = 89.0f;
    }
    else if (cameraPitch < -89.0f)
    {
        cameraPitch = -89.0f;
    }

    //Modification of direction vector based on mouse turning
    vec3 direction;
    direction.x = cos(radians(cameraYaw)) * cos(radians(cameraPitch));
    direction.y = sin(radians(cameraPitch));
    direction.z = sin(radians(cameraYaw)) * cos(radians(cameraPitch));
    cameraFront = normalize(direction);
}

void ProcessUserInput(GLFWwindow* window)
{
    //Closes window on 'exit' key press
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }

    //Extent to which to move in one instance
    const float movementSpeed = 1.4f * deltaTime;
    vec3 moveDir(0.0f),front(cameraFront.x,0.0f, cameraFront.z);
    //WASD controls
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS){
        moveDir += normalize(front);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS){
        moveDir -= normalize(front);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS){
        moveDir -= normalize(cross(front, cameraUp));
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS){
        moveDir += normalize(cross(front, cameraUp));
    }
    if (length(moveDir) > 0.0f) {
        cameraPosition += normalize(moveDir) * movementSpeed;
    }
    if (glfwGetKey(window, GLFW_KEY_F6) == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        mouseActive = false;
        mouseFirstEntry = true;
    }
    if (glfwGetKey(window, GLFW_KEY_F5) == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        mouseActive = true;
    }
}

void SetMatrices(Shader& Shaders) {
    mat4 mvp = projection * view * model;
    //Setting of uniform with Shader class
    Shaders.setMat4("mvpIn", mvp);
}