#ifdef WIN32
#include <windows.h>
#endif

// OpenGL includes
#include <GL/freeglut.h>
#include <GL/glut.h>
#include <bits/stdc++.h>

// Project includes
#include "2005075_classes.h"
#include "bitmap_image.hpp"


// Scene configuration
std::string sceneFileName;
int recursionLevel;              // Ray tracing recursion depth
int imageWidth, imageHeight;     // Output image dimensions
double viewAngle = 80;           // Camera field of view
double farPlaneDistance = 500.0; // Far clipping plane
int capturedImageCount = 0;      // Counter for output images

// Performance settings
bool enableMultithreading = true;
unsigned int threadCount = std::thread::hardware_concurrency();

// Scene objects (as per task requirements)
Camera camera(Vector3D(125, -125, 125), Vector3D(0, 0, 0), Vector3D(0, 0, 1), 2, 0.5);
std::vector<Object *> objects;        // Global objects vector
std::vector<LightSource *> lightSources; // Global light sources vector
Floor* floorObject = nullptr;         // Floor reference for texture toggling


void initializeScene();
void displayScene();
void idleCallback();
void handleKeyboard(unsigned char key, int x, int y);    // Handle normal keys
void handleSpecialKeys(int key, int x, int y);           // Handle special keys
void loadData(const std::string &filename, const std::string &textureFile = "");              // Load scene from file
void capture();                                          // Ray tracing capture (key '0')
void cleanupMemory();                                    // Memory cleanup

std::string globalTextureFileName = "";

void initializeScene() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    loadData(sceneFileName, globalTextureFileName);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(viewAngle, 1.0, 1.0, farPlaneDistance);
}



void capture() {
    
    // Initialize bitmap image with black background
    bitmap_image image(imageWidth, imageHeight);
    image.set_all_channels(0, 0, 0);

    // Calculate viewing window parameters (as per task pseudocode)
    double planeDistance = 1.0;
    double windowHeight = 2 * tan(viewAngle * PI / 360.0) * planeDistance;
    double windowWidth = windowHeight;
    
    // Calculate top-left corner of viewing window
    Vector3D topLeft = camera.pos + planeDistance * camera.look - 
                     (windowWidth / 2.0) * camera.right + 
                     (windowHeight / 2.0) * camera.up;
    
    // Calculate pixel dimensions
    double pixelWidth = windowWidth / imageWidth;
    double pixelHeight = windowHeight / imageHeight;

    // Adjust to center of grid cells (as per task pseudocode)
    topLeft += 0.5 * pixelWidth * camera.right - 0.5 * pixelHeight * camera.up;


    auto renderImageSegment = [&](int startColumn, int endColumn) {
        // Process each column in the assigned segment
        for (int column = startColumn; column < endColumn; column++) {
            for (int row = 0; row < imageHeight; row++) {
                // Calculate current pixel position in 3D space
                Vector3D currentPixel = topLeft + column * pixelWidth * camera.right - 
                                    row * pixelHeight * camera.up;

                // Cast ray from camera through current pixel
                Ray ray(currentPixel, currentPixel - camera.pos);

                // Find nearest intersecting object (as per task pseudocode)
                int nearestObjectIndex = -1;
                double minimumDistance = 1e9;
                
                for (int objectIndex = 0; objectIndex < objects.size(); objectIndex++) {
                    Object *currentObject = objects[objectIndex];
                    double intersectionDistance = currentObject->find_ray_intersection(ray);
                    if (intersectionDistance > 0 && intersectionDistance < minimumDistance) {
                        minimumDistance = intersectionDistance;
                        nearestObjectIndex = objectIndex;
                    }
                }

                // Skip if no intersection found
                if (nearestObjectIndex == -1) continue;
                
                // Far plane clipping
                double distance = camera.look.dot(minimumDistance * ray.dir);
                if (distance > farPlaneDistance) continue;
                
                // Compute pixel color using Phong lighting and reflections
                Color pixelColor(0, 0, 0);
                objects[nearestObjectIndex]->shade(ray, pixelColor, recursionLevel);
                pixelColor.clamp();  // Ensure [0,1] range as per task requirements

                // Set pixel in output image
                image.set_pixel(column, row, 255 * pixelColor.r, 255 * pixelColor.g, 255 * pixelColor.b);
            }
        }
    };


    if (enableMultithreading && threadCount > 1) {
        // Multithreaded rendering for performance
        std::vector<std::thread> threads;
        int columnsPerThread = imageWidth / threadCount;
        
        for (int threadIndex = 0; threadIndex < threadCount; threadIndex++) {
            int startColumn = threadIndex * columnsPerThread;
            int endColumn = (threadIndex == threadCount - 1) ? imageWidth : (threadIndex + 1) * columnsPerThread;
            threads.push_back(std::thread(renderImageSegment, startColumn, endColumn));
        }
        
        // Wait for all threads to complete
        for (auto &thread : threads) thread.join();
    } else {
        // Single-threaded rendering
        renderImageSegment(0, imageWidth);
    }


    std::string outputFileName = "Output_1" + std::to_string(++capturedImageCount) + ".bmp";
    image.save_image(outputFileName);
    
    std::cout << "Image captured to " << outputFileName << std::endl;
}

void cleanupMemory() {
    for (Object *object : objects) delete object;
    objects.clear();

    for (LightSource *light : lightSources) delete light;
    lightSources.clear();
}


void loadData(const std::string &filename, const std::string &textureFile) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Scene file '" << filename << "' not found" << std::endl;
        return;
    }

    // Read recursion level and image dimensions (as per scene file format)
    int pixelDimension;
    file >> recursionLevel >> pixelDimension;
    imageWidth = imageHeight = pixelDimension;

    // Read object count
    int objectCount;
    file >> objectCount;
    std::cout << "Loading " << objectCount << " objects..." << std::endl;


    for (int i = 0; i < objectCount; i++) {
        std::string objectType;
        file >> objectType;

        if (objectType == "sphere") {
            // Load sphere parameters
            double centerX, centerY, centerZ, radius;
            file >> centerX >> centerY >> centerZ >> radius;
            double red, green, blue;
            file >> red >> green >> blue;
            double ambientCoeff, diffuseCoeff, specularCoeff, reflectionCoeff;
            file >> ambientCoeff >> diffuseCoeff >> specularCoeff >> reflectionCoeff;
            int shineExponent;
            file >> shineExponent;
            Vector3D sphereCenter(centerX, centerY, centerZ);
            Object *sphereObject = new Sphere(sphereCenter, radius);
            sphereObject->set_color(red, green, blue);
            sphereObject->set_coefficients(ambientCoeff, diffuseCoeff, specularCoeff, reflectionCoeff);
            sphereObject->set_shine(shineExponent);
            objects.push_back(sphereObject);
        } else if (objectType == "triangle") {
            // Load triangle parameters
            double x1, y1, z1, x2, y2, z2, x3, y3, z3;
            file >> x1 >> y1 >> z1 >> x2 >> y2 >> z2 >> x3 >> y3 >> z3;
            Vector3D vertex1(x1, y1, z1), vertex2(x2, y2, z2), vertex3(x3, y3, z3);
            double red, green, blue;
            file >> red >> green >> blue;
            double ambientCoeff, diffuseCoeff, specularCoeff, reflectionCoeff;
            file >> ambientCoeff >> diffuseCoeff >> specularCoeff >> reflectionCoeff;
            int shineExponent;
            file >> shineExponent;
            Object *triangleObject = new Triangle(vertex1, vertex2, vertex3);
            triangleObject->set_color(red, green, blue);
            triangleObject->set_coefficients(ambientCoeff, diffuseCoeff, specularCoeff, reflectionCoeff);
            triangleObject->set_shine(shineExponent);
            objects.push_back(triangleObject);
        } else if (objectType == "general") {
            // Load general quadratic surface parameters
            double A, B, C, D, E, F, G, H, I, J;
            file >> A >> B >> C >> D >> E >> F >> G >> H >> I >> J;
            double refX, refY, refZ;
            file >> refX >> refY >> refZ;
            double length, width, height;
            file >> length >> width >> height;
            double red, green, blue;
            file >> red >> green >> blue;
            double ambientCoeff, diffuseCoeff, specularCoeff, reflectionCoeff;
            file >> ambientCoeff >> diffuseCoeff >> specularCoeff >> reflectionCoeff;
            int shineExponent;
            file >> shineExponent;
            Vector3D referencePoint(refX, refY, refZ);
            Object *quadricObject = new GeneralQuadraticSurface(A, B, C, D, E, F, G, H, I, J, 
                                                               referencePoint, length, width, height);
            quadricObject->set_color(red, green, blue);
            quadricObject->set_coefficients(ambientCoeff, diffuseCoeff, specularCoeff, reflectionCoeff);
            quadricObject->set_shine(shineExponent);
            objects.push_back(quadricObject);
        } else {
            std::cerr << "Error reading file: Unknown object type" << std::endl;
            return;
        }
    }

    floorObject = new Floor(1000, 50);  // Floor width = 1000, tile width = 50
    floorObject->set_coefficients(0.4, 0.2, 0.2, 0.2);  // Set material properties
    floorObject->set_shine(1);
    
    // Load texture if provided, otherwise use checkerboard
    if (!textureFile.empty()) {
        if (floorObject->loadTexture(textureFile)) {
            floorObject->setTextureMode(true);
            std::cout << "Floor texture loaded successfully: " << textureFile << std::endl;
        } else {
            std::cout << "Could not load texture file: " << textureFile << ". Using checkerboard pattern." << std::endl;
            floorObject->setTextureMode(false);
        }
    } else {
        std::cout << "No texture file provided. Using checkerboard pattern." << std::endl;
        floorObject->setTextureMode(false);
    }
    
    objects.push_back(floorObject);  // Add floor to objects vector

    int pointLightCount;
    file >> pointLightCount;
    std::cout << "Loading " << pointLightCount << " point lights..." << std::endl;
    
    for (int i = 0; i < pointLightCount; i++) {
        double posX, posY, posZ;
        file >> posX >> posY >> posZ;
        double red, green, blue;
        file >> red >> green >> blue;
        Vector3D lightPosition(posX, posY, posZ);
        LightSource *pointLight = new PointLight(lightPosition, red, green, blue);
        lightSources.push_back(pointLight);
    }

    int spotLightCount;
    file >> spotLightCount;
    std::cout << "Loading " << spotLightCount << " spot lights..." << std::endl;
    
    for (int i = 0; i < spotLightCount; i++) {
        double posX, posY, posZ;
        file >> posX >> posY >> posZ;
        double red, green, blue;
        file >> red >> green >> blue;
        Vector3D lightPosition(posX, posY, posZ);
        double dirX, dirY, dirZ;
        file >> dirX >> dirY >> dirZ;
        double cutoffAngle;
        file >> cutoffAngle;
        Vector3D lightDirection(dirX, dirY, dirZ);
        LightSource *spotLight = new SpotLight(lightPosition, red, green, blue, lightDirection, cutoffAngle);
        lightSources.push_back(spotLight);
    }

    file.close();
    std::cout << "Scene loaded successfully!" << std::endl;
    std::cout << "Total objects: " << objects.size() << ", Total lights: " << lightSources.size() << std::endl;
}

void displayScene() {
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(camera.pos.x, camera.pos.y, camera.pos.z,
              camera.pos.x + camera.look.x, camera.pos.y + camera.look.y,
              camera.pos.z + camera.look.z, camera.up.x, camera.up.y, camera.up.z);
    
    for (Object *object : objects) object->draw();
    glutSwapBuffers();
}

void idleCallback() { 
    glutPostRedisplay(); 
}

void handleKeyboard(unsigned char key, int x, int y) {
    switch (key) {
        case '0':
            capture();  // RAY TRACING CAPTURE
            break;
            
        // Camera rotation controls (Keys 1-6 as per task requirements)
        case '1':
            camera.look_left();           // Rotate/Look left
            break;
        case '2':
            camera.look_right();          // Rotate/Look right
            break;
        case '3':
            camera.look_up();             // Look up
            break;
        case '4':
            camera.look_down();           // Look down
            break;
        case '5':
            camera.tilt_clockwise();      // Tilt clockwise
            break;
        case '6':
            camera.tilt_counterclockwise(); // Tilt counterclockwise
            break;
            
            
        default:
            break;
    }
}

void handleSpecialKeys(int key, int x, int y) {
    switch (key) {
        // Arrow key movement controls (as per task requirements)
        case GLUT_KEY_UP:
            camera.move_forward();        // Move forward
            break;
        case GLUT_KEY_DOWN:
            camera.move_backward();       // Move backward
            break;
        case GLUT_KEY_LEFT:
            camera.move_left();           // Move left
            break;
        case GLUT_KEY_RIGHT:
            camera.move_right();          // Move right
            break;
            
        // Page keys for vertical movement
        case GLUT_KEY_PAGE_UP:
            camera.move_up();             // Move up
            break;
        case GLUT_KEY_PAGE_DOWN:
            camera.move_down();           // Move down
            break;
            
        default:
            break;
    }
}

int main(int argc, char **argv) {
    // Parse command line arguments
    std::string textureFileName = "";
    
    if (argc < 2) {
        sceneFileName = "scene.txt";  // Default scene file
        std::cout << "Using default scene file: scene.txt" << std::endl;
    } else {
        sceneFileName = argv[1];
        std::cout << "Using scene file: " << sceneFileName << std::endl;
        
        if (argc >= 3) {
            textureFileName = argv[2];
            std::cout << "Using texture file: " << textureFileName << std::endl;
        }
    }
    
    globalTextureFileName = textureFileName;

    // Initialize OpenGL and GLUT
    glutInit(&argc, argv);
    glutInitWindowSize(768, 768);
    glutInitWindowPosition(100, 100);
    glEnable(GLUT_MULTISAMPLE);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH | GLUT_MULTISAMPLE);
    glutCreateWindow("Ray Tracing - Student ID: 2005075");
    
    // Register callback functions
    glutDisplayFunc(displayScene);
    glutKeyboardFunc(handleKeyboard);    // Normal keys (0-9, letters)
    glutSpecialFunc(handleSpecialKeys);  // Special keys (arrows, etc.)
    glutIdleFunc(idleCallback);
    
    // Initialize scene (load objects and lights)
    initializeScene();
    
    // Print control instructions
    std::cout << "\n========== CONTROLS ==========" << std::endl;
    std::cout << "Arrow Keys: Move camera (forward/back/left/right)" << std::endl;
    std::cout << "Page Up/Down: Move camera up/down" << std::endl;
    std::cout << "Keys 1-6: Rotate camera (left/right/up/down/tilt)" << std::endl;
    std::cout << "Key 0: Capture ray-traced image" << std::endl;
    std::cout << "==============================\n" << std::endl;

    // Set cleanup function
    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);
    glutCloseFunc(cleanupMemory);

    // Start main loop
    glutMainLoop();

    return 0;
}