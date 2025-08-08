#include <bits/stdc++.h>
#include "bmp_image_codes/bitmap_image.hpp"

using namespace std;

#define PI (2.0 * acos(0.0))
#define EPSILON 1e-9

// Input file paths
const string testCaseNumber = "1";
const string SCENE_FILE = "testcases/"+testCaseNumber+"/scene.txt";
const string CONFIG_FILE = "testcases/"+testCaseNumber+"/config.txt";

// Output file paths
const string STAGE1_OUTPUT = "output/stage1.txt";
const string STAGE2_OUTPUT = "output/stage2.txt";
const string STAGE3_OUTPUT = "output/stage3.txt";
const string ZBUFFER_OUTPUT = "output/z_buffer.txt";
const string IMAGE_OUTPUT = "output/out.bmp";


struct Vector4D {
    double x, y, z, w;

    // Constructors
    Vector4D() : x(0.0), y(0.0), z(0.0), w(1.0) {}
    Vector4D(double x, double y, double z) : x(x), y(y), z(z), w(1.0) {}
    Vector4D(double x, double y, double z, double w) : x(x), y(y), z(z), w(w) {}
    Vector4D(const Vector4D& other) : x(other.x), y(other.y), z(other.z), w(other.w) {}

    // Arithmetic operations
    Vector4D add(const Vector4D& other) const {
        return Vector4D(x + other.x, y + other.y, z + other.z);
    }
    
    Vector4D subtract(const Vector4D& other) const {
        return Vector4D(x - other.x, y - other.y, z - other.z);
    }
    
    Vector4D multiply(double scalar) const {
        return Vector4D(x * scalar, y * scalar, z * scalar);
    }
    
    Vector4D divide(double scalar) const {
        if (abs(scalar) < EPSILON) {
            throw invalid_argument("Division by zero in Vector4D divide");
        }
        return Vector4D(x / scalar, y / scalar, z / scalar);
    }
    
    // Dot product
    double dot(const Vector4D& other) const {
        return x * other.x + y * other.y + z * other.z;
    }
    
    // Cross product
    Vector4D cross(const Vector4D& other) const {
        return Vector4D(y * other.z - z * other.y,
                 z * other.x - x * other.z,
                 x * other.y - y * other.x);
    }

    // Utility functions
    double length() const {
        return sqrt(x * x + y * y + z * z);
    }

    void normalize() {
        double len = length();
        if (len < EPSILON) {
            throw runtime_error("Cannot normalize zero-length vector");
        }
        x /= len;
        y /= len;
        z /= len;
    }

    Vector4D normalized() const {
        Vector4D result(*this);
        result.normalize();
        return result;
    }

    void scaleDown() {
        if (abs(w) < EPSILON) {
            throw runtime_error("Cannot scale down point with w = 0");
        }
        x /= w;
        y /= w;
        z /= w;
        w = 1.0;
    }

    // Stream operators
    friend ostream& operator<<(ostream& out, const Vector4D& p) {
        out << "(" << p.x << "," << p.y << "," << p.z << ") : " << p.w;
        return out;
    }

    friend istream& operator>>(istream& in, Vector4D& p) {
        in >> p.x >> p.y >> p.z;
        p.w = 1.0;
        return in;
    }

    friend ofstream& operator<<(ofstream& output, const Vector4D& p) {
        output << fixed << setprecision(7) << p.x << " " << p.y << " " << p.z;
        return output;
    }
};


struct Triangle {
    Vector4D points[3];
    int color[3];

    Triangle() {
        color[0] = rand() % 255 + 1;
        color[1] = rand() % 255 + 1;
        color[2] = rand() % 255 + 1;
    }
};


struct Matrix {
    vector<vector<double>> data;
    int size;

    // Constructors
    Matrix() : size(4) {
        data.resize(size, vector<double>(size, 0.0));
    }

    Matrix(int dimension) : size(dimension) {
        data.resize(size, vector<double>(size, 0.0));
    }

    // Matrix-Matrix multiplication
    Matrix multiply(const Matrix& other) const {
        if (size != other.size) {
            throw invalid_argument("Matrix dimensions must match for multiplication");
        }
        
        Matrix result(size);
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                for (int k = 0; k < size; k++) {
                    result.data[i][j] += data[i][k] * other.data[k][j];
                }
            }
        }
        return result;
    }

    // Matrix-Vector multiplication
    Vector4D transform(const Vector4D& point) const {
        double pointVec[4] = {point.x, point.y, point.z, point.w};
        double result[4] = {0.0, 0.0, 0.0, 0.0};

        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                result[i] += data[i][j] * pointVec[j];
            }
        }

        Vector4D transformedPoint(result[0], result[1], result[2], result[3]);
        transformedPoint.scaleDown();
        return transformedPoint;
    }

    // Matrix creation functions
    void identity() {
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                data[i][j] = (i == j) ? 1.0 : 0.0;
            }
        }
    }

    void translate(const Vector4D& translation) {
        identity();
        data[0][3] = translation.x;
        data[1][3] = translation.y;
        data[2][3] = translation.z;
    }

    void scale(const Vector4D& scaling) {
        identity();
        data[0][0] = scaling.x;
        data[1][1] = scaling.y;
        data[2][2] = scaling.z;
    }

    void rotate(double angleDegrees, const Vector4D& axis) {
        identity();
        
        Vector4D a = axis;
        a.normalize();
        
        Vector4D x(1, 0, 0);
        Vector4D y(0, 1, 0);
        Vector4D z(0, 0, 1);

        Vector4D c1 = rodrigues(x, a, angleDegrees);
        Vector4D c2 = rodrigues(y, a, angleDegrees);
        Vector4D c3 = rodrigues(z, a, angleDegrees);

        data[0][0] = c1.x; data[0][1] = c2.x; data[0][2] = c3.x;
        data[1][0] = c1.y; data[1][1] = c2.y; data[1][2] = c3.y;
        data[2][0] = c1.z; data[2][1] = c2.z; data[2][2] = c3.z;
    }

    void view(const Vector4D& eye, const Vector4D& look, const Vector4D& up) {
        identity();
        
        Vector4D l = look.subtract(eye);
        l.normalize();
        Vector4D r = l.cross(up);
        r.normalize();
        Vector4D u = r.cross(l);
        u.normalize();

        data[0][0] = r.x; data[0][1] = r.y; data[0][2] = r.z;
        data[1][0] = u.x; data[1][1] = u.y; data[1][2] = u.z;
        data[2][0] = -l.x; data[2][1] = -l.y; data[2][2] = -l.z;

        Matrix translation;
        translation.translate(Vector4D(-eye.x, -eye.y, -eye.z));
        *this = (*this).multiply(translation);
    }

    void project(double fovYDegrees, double aspectRatio, double nearPlane, double farPlane) {
        identity();
        
        double fovX = fovYDegrees * aspectRatio;
        double angleR = (fovX / 2) * PI / 180.0;
        double r = nearPlane * tan(angleR);
        double angleT = (fovYDegrees / 2) * PI / 180.0;
        double t = nearPlane * tan(angleT);
        
        data[0][0] = nearPlane / r;
        data[1][1] = nearPlane / t;
        data[2][2] = -(farPlane + nearPlane) / (farPlane - nearPlane);
        data[3][2] = -1.0;
        data[2][3] = -2.0 * farPlane * nearPlane / (farPlane - nearPlane);
        data[3][3] = 0.0;
    }

private:
    // Rodrigues' formula
    Vector4D rodrigues(const Vector4D& x, const Vector4D& a, double theta) const {
        double rad = theta * PI / 180.0;
        return x.multiply(cos(rad)).add(a.multiply(a.dot(x)).multiply(1 - cos(rad))).add(a.cross(x).multiply(sin(rad)));
    }
};

// Configuration structure
struct Config {
    int screenWidth, screenHeight;
    double leftX, rightX, bottomY, topY;
    double zMin, zMax;
    double dx, dy;
    double pixelCenterTopY, pixelCenterLeftX;
    
    void calcDerived() {
        rightX = -leftX;
        topY = -bottomY;
        dx = (rightX - leftX) / screenWidth;
        dy = (topY - bottomY) / screenHeight;
        pixelCenterTopY = topY - dy / 2.0;
        pixelCenterLeftX = leftX + dx / 2.0;
    }
};

// Scene parameters structure
struct Scene {
    Vector4D eye, look, up;
    double fovY, aspectRatio, near, far;
};

// Function declarations
bool readScene(const string& filename, Scene& params);
bool readConfig(const string& filename, Config& config);
int modelTransform(const string& inputFile, const string& outputFile);
bool viewTransform(const string& inputFile, const string& outputFile, 
                   const Scene& params, int triangleCount);
bool projectTransform(const string& inputFile, const string& outputFile, 
                      const Scene& params, int triangleCount);
bool render(const string& inputFile, const Config& config, int triangleCount);
void processTriangle(ifstream& input, ofstream& output, const Matrix& transform);
Matrix processTransform(const string& command, ifstream& input, stack<Matrix>& transformStack);

int main() {
    srand(31);
    try {
        // Read scene parameters
        Scene sceneParams;
        if (!readScene(SCENE_FILE, sceneParams)) {
            cerr << "Error: Failed to read scene parameters" << endl;
            return 1;
        }

        // Stage 1:
        cout << "Stage 1: Modeling Transformation..." << endl;
        int triangleCount = modelTransform(SCENE_FILE, STAGE1_OUTPUT);
        if (triangleCount <= 0) {
            cerr << "Error: Modeling transformation failed" << endl;
            return 1;
        }
        cout << "Processed " << triangleCount << " triangles" << endl;

        // Stage 2:
        cout << "Stage 2: View Transformation..." << endl;
        if (!viewTransform(STAGE1_OUTPUT, STAGE2_OUTPUT, sceneParams, triangleCount)) {
            cerr << "Error: View transformation failed" << endl;
            return 1;
        }

        // Stage 3: Projection Transformation
        cout << "Stage 3: Projection Transformation..." << endl;
        if (!projectTransform(STAGE2_OUTPUT, STAGE3_OUTPUT, sceneParams, triangleCount)) {
            cerr << "Error: Projection transformation failed" << endl;
            return 1;
        }

        // Stage 4:
        cout << "Stage 4: Z-Buffer Rendering..." << endl;
        Config renderConfig;
        if (!readConfig(CONFIG_FILE, renderConfig)) {
            cerr << "Error: Failed to read render configuration" << endl;
            return 1;
        }

        if (!render(STAGE3_OUTPUT, renderConfig, triangleCount)) {
            cerr << "Error: Z-buffer rendering failed" << endl;
            return 1;
        }

        cout << "Graphics pipeline completed successfully!" << endl;
        return 0;

    } catch (const exception& e) {
        cerr << "Exception: " << e.what() << endl;
        return 1;
    }
}

bool readScene(const string& filename, Scene& params) {
    ifstream input(filename);
    if (!input.is_open()) {
        cerr << "Error: Cannot open " << filename << endl;
        return false;
    }

    input >> params.eye >> params.look >> params.up;
    input >> params.fovY >> params.aspectRatio >> params.near >> params.far;
    
    return input.good();
}

bool readConfig(const string& filename, Config& config) {
    cout << "Attempting to read config from: " << filename << endl;
    
    ifstream input(filename);
    if (!input.is_open()) {
        cerr << "Error: Cannot open " << filename << endl;
        return false;
    }
    
    cout << "File opened successfully" << endl;

    if (!(input >> config.screenWidth)) {
        cerr << "Error: Failed to read screenWidth" << endl;
        return false;
    }
    if (!(input >> config.screenHeight)) {
        cerr << "Error: Failed to read screenHeight" << endl;
        return false;
    }
    cout << "Read screen dimensions: " << config.screenWidth << " x " << config.screenHeight << endl;
    
    if (!(input >> config.leftX)) {
        cerr << "Error: Failed to read leftX" << endl;
        return false;
    }
    if (!(input >> config.bottomY)) {
        cerr << "Error: Failed to read bottomY" << endl;
        return false;
    }
    cout << "Read left/bottom: " << config.leftX << ", " << config.bottomY << endl;
    
    if (!(input >> config.zMin)) {
        cerr << "Error: Failed to read zMin" << endl;
        return false;
    }
    if (!(input >> config.zMax)) {
        cerr << "Error: Failed to read zMax" << endl;
        return false;
    }
    cout << "Read z range: " << config.zMin << " to " << config.zMax << endl;

    config.calcDerived();
    cout << "Configuration read successfully!" << endl;
    return true;
}


int modelTransform(const string& inputFile, const string& outputFile) {
    ifstream input(inputFile);
    ofstream output(outputFile);
    
    if (!input.is_open() || !output.is_open()) {
        return -1;
    }

    // Skip scene params (already read)
    Vector4D eye, look, up;
    double fovY, aspectRatio, near, far;
    input >> eye >> look >> up >> fovY >> aspectRatio >> near >> far;

    // Init transformation stack
    stack<Matrix> transformStack;
    Matrix identity(4);
    identity.identity();
    transformStack.push(identity);

    int triangleCount = 0;
    string command;

    while (input >> command) {
        if (command == "triangle") {
            processTriangle(input, output, transformStack.top());
            triangleCount++;
        }
        else if (command == "end") {
            break;
        }
        else if (command == "push") {
            transformStack.push(transformStack.top());
        }
        else if (command == "pop") {
            if (transformStack.size() > 1) {
                transformStack.pop();
            }
            else {
                cerr << "Warning: Attempted to pop from empty stack" << endl;
            }
        }
        else {
            Matrix newTransform = processTransform(command, input, transformStack);
            transformStack.pop();
            transformStack.push(newTransform);
        }
    }

    return triangleCount;
}

void processTriangle(ifstream& input, ofstream& output, const Matrix& transform) {
    Vector4D vertices[3];
    
    for (int i = 0; i < 3; i++) {
        input >> vertices[i];
        vertices[i] = transform.transform(vertices[i]);
        output << vertices[i] << endl;
    }
    output << endl;
}

Matrix processTransform(const string& command, ifstream& input, stack<Matrix>& transformStack) {
    Matrix result = transformStack.top();
    
    if (command == "translate") {
        Vector4D translation;
        input >> translation;
        Matrix translationMatrix(4);
        translationMatrix.translate(translation);
        result = result.multiply(translationMatrix);
    }
    else if (command == "scale") {
        Vector4D scaling;
        input >> scaling.x >> scaling.y >> scaling.z;
        Matrix scalingMatrix(4);
        scalingMatrix.scale(scaling);
        result = result.multiply(scalingMatrix);
    }
    else if (command == "rotate") {
        double angle;
        Vector4D axis;
        input >> angle >> axis.x >> axis.y >> axis.z;
        Matrix rotationMatrix(4);
        rotationMatrix.rotate(angle, axis);
        result = result.multiply(rotationMatrix);
    }
    
    return result;
}

bool viewTransform(const string& inputFile, const string& outputFile, 
                   const Scene& params, int triangleCount) {
    ifstream input(inputFile);
    ofstream output(outputFile);
    
    if (!input.is_open() || !output.is_open()) {
        return false;
    }

    Matrix viewTransform(4);
    viewTransform.view(params.eye, params.look, params.up);

    for (int i = 0; i < triangleCount; i++) {
        Vector4D vertices[3];
        for (int j = 0; j < 3; j++) {
            input >> vertices[j];
            vertices[j] = viewTransform.transform(vertices[j]);
            output << vertices[j] << endl;
        }
        output << endl;
    }

    return true;
}

bool projectTransform(const string& inputFile, const string& outputFile, 
                      const Scene& params, int triangleCount) {
    ifstream input(inputFile);
    ofstream output(outputFile);
    
    if (!input.is_open() || !output.is_open()) {
        return false;
    }

    Matrix projectionTransform(4);
    projectionTransform.project(params.fovY, params.aspectRatio, params.near, params.far);

    for (int i = 0; i < triangleCount; i++) {
        Vector4D vertices[3];
        for (int j = 0; j < 3; j++) {
            input >> vertices[j];
            vertices[j] = projectionTransform.transform(vertices[j]);
            output << vertices[j] << endl;
        }
        output << endl;
    }

    return true;
}


bool render(const string& inputFile, const Config& config, int triangleCount) {
    ifstream input(inputFile);
    ofstream zbufferOutput(ZBUFFER_OUTPUT);
    
    if (!input.is_open() || !zbufferOutput.is_open()) {
        return false;
    }

    double dx = (config.rightX - config.leftX) / config.screenWidth;
    double dy = (config.topY - config.bottomY) / config.screenHeight;
    
    double topY = config.topY - dy/2;
    double leftX = config.leftX + dx/2;
    double bottomY = config.bottomY + dy/2;
    double rightX = config.rightX - dx/2;

    // Initialize Z-buffer and image
    vector<vector<double>> zBuffer(config.screenHeight, 
                                  vector<double>(config.screenWidth, config.zMax));
    
    bitmap_image image(config.screenWidth, config.screenHeight);
    
    for (int i = 0; i < config.screenWidth; i++) {
        for (int j = 0; j < config.screenHeight; j++) {
            image.set_pixel(i, j, 0, 0, 0);
        }
    }

    for (int triangleIndex = 0; triangleIndex < triangleCount; triangleIndex++) {
        Triangle triangle;
        
        for (int i = 0; i < 3; i++) {
            input >> triangle.points[i];
        }

        double minY = min({triangle.points[0].y, triangle.points[1].y, triangle.points[2].y});
        double maxY = max({triangle.points[0].y, triangle.points[1].y, triangle.points[2].y});

        int top_scanline, bottom_scanline;
        
        if (maxY > topY) {
            top_scanline = 0;
        } else {
            top_scanline = (int)round((topY - maxY) / dy);
        }
        
        if (minY < bottomY) {
            bottom_scanline = config.screenHeight - 1;
        } else {
            bottom_scanline = (int)round((topY - minY) / dy);
        }
        
        top_scanline = max(0, top_scanline);
        bottom_scanline = min(config.screenHeight - 1, bottom_scanline);

        for (int row_no = top_scanline; row_no <= bottom_scanline; row_no++) {
            double ys = topY - row_no * dy;
            
            vector<pair<double, double>> intersections;
            
            for (int i = 0; i < 3; i++) {
                int j = (i + 1) % 3;
                
                // Skip horizontal edges
                if (triangle.points[i].y == triangle.points[j].y) continue;
                
                double y1 = triangle.points[i].y;
                double y2 = triangle.points[j].y;
                
                if ((ys >= min(y1, y2)) && (ys <= max(y1, y2))) {
                    double t = (ys - y1) / (y2 - y1);
                    double x_intersect = triangle.points[i].x + t * (triangle.points[j].x - triangle.points[i].x);
                    double z_intersect = triangle.points[i].z + t * (triangle.points[j].z - triangle.points[i].z);
                    
                    intersections.push_back({x_intersect, z_intersect});
                }
            }
            
            // Should have exactly 2 intersections for a valid scanline
            if (intersections.size() != 2) continue;
            
            if (intersections[0].first > intersections[1].first) {
                swap(intersections[0], intersections[1]);
            }
            
            double x_left = intersections[0].first;
            double z_left = intersections[0].second;
            double x_right = intersections[1].first;
            double z_right = intersections[1].second;
            
            int left_intersecting_column, right_intersecting_column;
            
            if (x_left < leftX) {
                left_intersecting_column = 0;
            } else {
                left_intersecting_column = (int)round((x_left - leftX) / dx);
            }
            
            if (x_right > rightX) {
                right_intersecting_column = config.screenWidth - 1;
            } else {
                right_intersecting_column = (int)round((x_right - leftX) / dx);
            }
            
            left_intersecting_column = max(0, left_intersecting_column);
            right_intersecting_column = min(config.screenWidth - 1, right_intersecting_column);
            
            for (int col_no = left_intersecting_column; col_no <= right_intersecting_column; col_no++) {
                double xs = leftX + col_no * dx;
                
                // Linear interpolation for z value
                double zs;
                if (x_right == x_left) {
                    zs = z_left;
                } else {
                    double t = (xs - x_left) / (x_right - x_left);
                    zs = z_left + t * (z_right - z_left);
                }
                
                if (zs < config.zMin) continue;
                
                if (zs < zBuffer[row_no][col_no]) {
                    zBuffer[row_no][col_no] = zs;
                    image.set_pixel(col_no, row_no, triangle.color[0], triangle.color[1], triangle.color[2]);
                }
            }
        }
    }

    // Save Z-buffer values (only those less than z_max)
    zbufferOutput << fixed << setprecision(6);
    for (int row = 0; row < config.screenHeight; row++) {
        for (int col = 0; col < config.screenWidth; col++) {
            if (zBuffer[row][col] < config.zMax) {
                zbufferOutput << zBuffer[row][col] << "\t";
            }
        }
        zbufferOutput << endl;
    }

    image.save_image(IMAGE_OUTPUT);
    
    return true;
}