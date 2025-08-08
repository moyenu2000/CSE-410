#ifndef CLASSES_H
#define CLASSES_H

// OpenGL and System Includes
#include <GL/glut.h>
#include <bits/stdc++.h>
#include "bitmap_image.hpp"


struct Color;
struct PhongCoefficients;
struct Vector3D;
struct Ray;
struct Camera;
class Object;
class Sphere;
class Triangle;
class GeneralQuadraticSurface;
class Floor;
struct LightSource;
struct PointLight;
struct SpotLight;

const double PI = 2 * acos(0.0);
const double EPS = 1e-6;

extern std::vector<Object*> objects;
extern std::vector<LightSource*> lightSources;

struct Color {
public:
    double r, g, b;
    
    // Constructors
    Color(double r = 0, double g = 0, double b = 0) : r(r), g(g), b(b) {}
    
    // Arithmetic operators
    Color operator+(const Color& c) const {
        return Color(r + c.r, g + c.g, b + c.b);
    }
    
    Color operator+=(const Color& c) {
        r += c.r, g += c.g, b += c.b;
        return *this;
    }
    
    Color operator*(const double& d) const {
        return Color(r * d, g * d, b * d);
    }
    
    Color operator*(const Color& c) const {
        Color ret(r * c.r, g * c.g, b * c.b);
        return ret;
    }
    
    Color operator*=(const double& d) {
        r *= d, g *= d, b *= d;
        return *this;
    }
    
    friend Color operator*(const double& d, const Color& c) {
        return Color(c.r * d, c.g * d, c.b * d);
    }
    
    // Utility functions
    void clamp() {
        r = std::min(1.0, std::max(0.0, r));
        g = std::min(1.0, std::max(0.0, g));
        b = std::min(1.0, std::max(0.0, b));
    }
};

struct PhongCoefficients {
public:
    double ambient;      // Ambient coefficient
    double diffuse;      // Diffuse coefficient  
    double specular;     // Specular coefficient
    double reflection;   // Reflection coefficient
    int shine;           // Shininess exponent
    
    PhongCoefficients(double ambient = 0, double diffuse = 0,
                      double specular = 0, double reflection = 0,
                      int shine = 0)
        : ambient(ambient),
          diffuse(diffuse),
          specular(specular),
          reflection(reflection),
          shine(shine) {}
};

// ========================================================================
// VECTOR3D CLASS - 3D vector with comprehensive operations
// ========================================================================
struct Vector3D {
public:
    double x, y, z;
    
    // Constructors
    Vector3D(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}
    
    // Arithmetic operators
    Vector3D operator+(const Vector3D& v) const {
        return Vector3D(x + v.x, y + v.y, z + v.z);
    }
    
    Vector3D operator+=(const Vector3D& v) {
        x += v.x, y += v.y, z += v.z;
        return *this;
    }
    
    Vector3D operator-(const Vector3D& v) const {
        return Vector3D(x - v.x, y - v.y, z - v.z);
    }
    
    Vector3D operator-=(const Vector3D& v) {
        x -= v.x, y -= v.y, z -= v.z;
        return *this;
    }
    
    Vector3D operator-() const { 
        return Vector3D(-x, -y, -z); 
    }
    
    Vector3D operator*(const double& d) const {
        return Vector3D(x * d, y * d, z * d);
    }
    
    friend Vector3D operator*(const double& d, const Vector3D& v) {
        return Vector3D(v.x * d, v.y * d, v.z * d);
    }
    
    Vector3D operator*=(const double& d) {
        x *= d, y *= d, z *= d;
        return *this;
    }
    
    Vector3D operator/(const double& d) const {
        if (fabs(d) <= EPS) throw std::invalid_argument("Division by zero");
        return Vector3D(x / d, y / d, z / d);
    }
    
    Vector3D operator/=(const double& d) {
        if (fabs(d) <= EPS) throw std::invalid_argument("Division by zero");
        x /= d, y /= d, z /= d;
        return *this;
    }
    
    const Vector3D& operator=(const Vector3D& v) {
        x = v.x, y = v.y, z = v.z;
        return *this;
    }
    
    // Vector3D operations
    double dot(const Vector3D& v) const {
        return x * v.x + y * v.y + z * v.z;
    }
    
    Vector3D cross(const Vector3D& v) const {
        return Vector3D(y * v.z - v.y * z, v.x * z - x * v.z, x * v.y - v.x * y);
    }
    
    Vector3D normalize() const {
        double length = sqrt(x * x + y * y + z * z);
        if (fabs(length) <= EPS)
            throw std::invalid_argument("Vector3D magnitude is 0");
        return Vector3D(x / length, y / length, z / length);
    }
    
    Vector3D rotate(const Vector3D& axis, double angle) const {
        double theta = angle * PI / 180;
        Vector3D k = axis.normalize();
        Vector3D v1 = *this * cos(theta);
        Vector3D v2 = k.cross(*this) * sin(theta);
        Vector3D v3 = k * k.dot(*this) * (1 - cos(theta));
        return v1 + v2 + v3;
    }
    
    double norm() const { 
        return sqrt(x * x + y * y + z * z); 
    }
    
    // Utility functions
    bool check_normalized() const {
        double length = sqrt(x * x + y * y + z * z);
        return fabs(length - 1) <= EPS;
    }
    
    bool check_orthogonal(const Vector3D& v) const {
        return fabs(this->dot(v)) <= EPS;
    }
    
    // I/O operators
    friend double distance(const Vector3D& a, const Vector3D& b) { 
        return (a - b).norm(); 
    }
    
    friend std::istream& operator>>(std::istream& is, Vector3D& v) {
        is >> v.x >> v.y >> v.z;
        return is;
    }
    
    friend std::ostream& operator<<(std::ostream& os, const Vector3D& v) {
        os << "Vector3D(" << v.x << ", " << v.y << ", " << v.z << ")";
        return os;
    }
};


struct Camera {
public:
    // Camera parameters
    double speed;            // Movement speed
    double rotation_speed;   // Rotation speed in degrees
    Vector3D pos;              // Camera position
    Vector3D up, right, look;  // Normalized direction Vector3Ds
    
    // Constructor
    Camera(const Vector3D& eye = Vector3D(5, 5, 5), const Vector3D& look_at = Vector3D(0, 0, 0),
           const Vector3D& up_Vector3D = Vector3D(0, 0, 1), double speed = 2, double rotation_speed = 0.5) {
        this->speed = speed;
        this->rotation_speed = rotation_speed;
        pos = eye;
        look = Vector3D(look_at.x - eye.x, look_at.y - eye.y, look_at.z - eye.z)
                   .normalize();
        if (fabs(look.dot(up_Vector3D)) <= EPS) {
            up = up_Vector3D.normalize();
            right = look.cross(up).normalize();
        } else {
            right.x = look.y, right.y = -look.x, right.z = 0;
            right = right.normalize();
            up = right.cross(look).normalize();
        }
    }
    
    // Movement functions (Arrow keys)
    void move_forward() { 
        pos += speed * look; 
    }
    
    void move_backward() { 
        pos -= speed * look; 
    }
    
    void move_left() { 
        pos -= speed * right; 
    }
    
    void move_right() { 
        pos += speed * right; 
    }
    
    void move_up() { 
        pos += speed * up; 
    }
    
    void move_down() { 
        pos -= speed * up; 
    }
    
    // Rotation functions (Number keys 1-6)
    void look_left() {
        look = look.rotate(up, rotation_speed);
        right = right.rotate(up, rotation_speed);
    }
    
    void look_right() {
        look = look.rotate(up, -rotation_speed);
        right = right.rotate(up, -rotation_speed);
    }
    
    void look_up() {
        look = look.rotate(right, rotation_speed);
        up = up.rotate(right, rotation_speed);
    }
    
    void look_down() {
        look = look.rotate(right, -rotation_speed);
        up = up.rotate(right, -rotation_speed);
    }
    
    void tilt_clockwise() {
        right = right.rotate(look, rotation_speed);
        up = up.rotate(look, rotation_speed);
    }
    
    void tilt_counterclockwise() {
        right = right.rotate(look, -rotation_speed);
        up = up.rotate(look, -rotation_speed);
    }
    
    // Special movement functions
    void move_up_same_ref() {
        double prev_dist = distance(pos, Vector3D(0, 0, 0));
        pos.z += speed;
        double cur_dist = distance(pos, Vector3D(0, 0, 0));
        double angle =
            acos((prev_dist * prev_dist + cur_dist * cur_dist - speed * speed) /
                 (2 * prev_dist * cur_dist));
        angle = 180 * angle / PI;
        look = look.rotate(right, -angle);
        up = up.rotate(right, -angle);
        right = look.cross(up).normalize();
    }
    
    void move_down_same_ref() {
        double prev_dist = distance(pos, Vector3D(0, 0, 0));
        pos.z -= speed;
        double cur_dist = distance(pos, Vector3D(0, 0, 0));
        double angle =
            acos((prev_dist * prev_dist + cur_dist * cur_dist - speed * speed) /
                 (2 * prev_dist * cur_dist));
        angle = 180 * angle / PI;
        look = look.rotate(right, angle);
        up = up.rotate(right, angle);
        right = look.cross(up).normalize();
    }
};


struct Ray {
public:
    Vector3D origin;  // Ray starting point
    Vector3D dir;     // Ray direction (normalized)
    
    Ray(const Vector3D& start, const Vector3D& dir) : origin(start) {
        this->dir = dir.normalize();
    }
};


struct LightSource {
public:
    Color color;           // Light color
    Vector3D light_position; // Light position
    enum LightType { POINT, SPOT } type;  // Light type
    
    // Constructor
    LightSource(const Vector3D& pos, double r, double g, double b,
                LightType type)
        : light_position(pos), color(r, g, b), type(type) {}
    
    // Pure virtual method
    virtual void draw() const = 0;  // OpenGL drawing
    virtual ~LightSource() {}
};


struct PointLight : public LightSource {
public:
    // Constructor
    PointLight(const Vector3D& pos, double r, double g, double b)
        : LightSource(pos, r, g, b, POINT) {}
    
    // Overridden method
    void draw() const override {
        glColor3f(1, 1, 0);
        glPushMatrix();
        glTranslatef(light_position.x, light_position.y, light_position.z);
        glutSolidSphere(4, 50, 50);
        glPopMatrix();
    }
};


struct SpotLight : public LightSource {
public:
    Vector3D light_direction;  // Light direction (normalized)
    double cutoff_angle;     // Cutoff angle in degrees
    
    // Constructor
    SpotLight(const Vector3D& pos, double r, double g, double b,
              const Vector3D& dir, double angle)
        : LightSource(pos, r, g, b, SPOT), cutoff_angle(angle) {
        light_direction = dir.normalize();
    }
    
    // Overridden method
    void draw() const override {
        glColor3f(0, 1, 1);
        glPushMatrix();
        glTranslatef(light_position.x, light_position.y, light_position.z);
        glutSolidSphere(2, 50, 50);
        glPopMatrix();
    }
};


class Object {
protected:
    Vector3D reference_point;       // Object reference point
    Color color;                  // Object color
    PhongCoefficients phong_coefficients;  // Material properties
    double red_refractive_index, green_refractive_index, blue_refractive_index;
    
    // Helper methods for ray tracing
    Vector3D get_reflection(const Vector3D& normal, const Vector3D& incident) const {
        return incident - normal * 2 * incident.dot(normal);
    }
    
    int get_next_reflection_object(Ray reflected_ray) const {
        int nearest_idx = -1;
        double t_min_reflection = 1e9;

        for (int k = 0; k < objects.size(); k++) {
            Object* o = objects[k];
            double t = o->find_ray_intersection(reflected_ray);
            if (t > 0 && t < t_min_reflection) {
                t_min_reflection = t;
                nearest_idx = k;
            }
        }

        return nearest_idx;
    }
    
    Vector3D get_refraction(const Vector3D& normal, const Vector3D& incident,
                          double n1, double n2) const {
        double n = n1 / n2;
        double cos_theta_i = -normal.dot(incident);
        double cos_theta_t = sqrt(1 - n * n * (1 - cos_theta_i * cos_theta_i));
        return incident * n + n * cos_theta_i - cos_theta_t * normal;
    }

public:
    // Constructor
    Object(const Vector3D& ref = Vector3D(0, 0, 0)) : reference_point(ref) {}
    
    // Pure virtual methods that must be implemented by derived classes
    virtual void draw() const = 0;  // OpenGL drawing
    virtual Vector3D get_normal(const Vector3D& point) const = 0;
    virtual double find_ray_intersection(Ray ray) const = 0;  // Ray-object intersection
    virtual void print() const = 0;
    
    // Virtual methods with default implementations
    virtual Color get_color_at(const Vector3D& point) const { 
        return color; 
    }
    
    virtual void shade(const Ray& ray, Color& color, int level) const {
        double t_intersect = find_ray_intersection(ray);
        if (level == 0 || t_intersect < 0) return;

        Vector3D intersection_point = ray.origin + ray.dir * t_intersect;
        Color object_local_color = get_color_at(intersection_point);

        color = object_local_color * phong_coefficients.ambient;

        Vector3D surface_normal = get_normal(intersection_point);
        if (ray.dir.dot(surface_normal) > 0) surface_normal = -surface_normal;

        for (LightSource* ls : lightSources) {
            Ray light_ray(ls->light_position,
                          intersection_point - ls->light_position);

            double beta;
            if (ls->type == LightSource::SPOT) {
                SpotLight* sls = (SpotLight*)ls;
                double dot = light_ray.dir.dot(sls->light_direction);
                double angle = acos(dot / (light_ray.dir.norm() *
                                           sls->light_direction.norm())) *
                               180.0 / PI;
                beta = fabs(angle * PI / 180);
                if (fabs(angle) >= sls->cutoff_angle) continue;
            }

            double t_cur = (intersection_point - ls->light_position).norm();
            if (t_cur < EPS) continue;

            bool obscured = false;
            for (Object* obj : objects) {
                double t = obj->find_ray_intersection(light_ray);
                if (t > EPS && t + EPS < t_cur) {
                    obscured = true;
                    break;
                }
            }
            if (obscured) continue;

            double lambert_value =
                std::max(0.0, surface_normal.dot(-light_ray.dir));

            if (lambert_value < EPS) continue;

            double epsilon = 2;
            color += ls->color * phong_coefficients.diffuse * lambert_value *
                     object_local_color *
                     (ls->type == LightSource::SPOT ? pow(cos(beta), epsilon) : 1);

            Ray reflected_ray(intersection_point,
                              get_reflection(surface_normal, light_ray.dir));
            double phong_value = std::max(0.0, reflected_ray.dir.dot(-ray.dir));
            color += ls->color * phong_coefficients.specular *
                     pow(phong_value, phong_coefficients.shine) *
                     object_local_color *
                     (ls->type == LightSource::SPOT ? pow(cos(beta), epsilon) : 1);
        }

        if (level == 0) return;

        Ray reflected_ray(intersection_point,
                          get_reflection(surface_normal, ray.dir));

        reflected_ray.origin +=
            reflected_ray.dir * EPS;

        int next_reflection_object_idx = get_next_reflection_object(reflected_ray);
        if (next_reflection_object_idx == -1) return;

        Color reflected_color(0, 0, 0);
        objects[next_reflection_object_idx]->shade(reflected_ray, reflected_color,
                                                   level - 1);
        color += reflected_color * phong_coefficients.reflection;
        return;
    }
    
    // Setter methods as per task requirements
    void set_color(double r, double g, double b) { 
        color = Color(r, g, b); 
    }
    
    void set_shine(int shine) { 
        phong_coefficients.shine = shine; 
    }
    
    void set_coefficients(double ambient, double diffuse, double specular,
                          double reflection) {
        phong_coefficients = PhongCoefficients(
            ambient, diffuse, specular, reflection, phong_coefficients.shine);
    }
    
    void set_refractive_indices(double r, double g, double b) {
        red_refractive_index = r;
        green_refractive_index = g;
        blue_refractive_index = b;
    }
    
    virtual ~Object() {}
};


class Floor : public Object {
private:
    // Texture-related members
    bitmap_image* texture_image;
    bool use_texture;
    GLuint texture_id;
    bool texture_loaded_to_gl;
    
    // Texture helper methods
    Color sampleTexture(double u, double v) const {
        if (!texture_image) {
            return Color(0.5, 0.5, 0.5);
        }
        
        u = std::max(0.0, std::min(1.0, u));
        v = std::max(0.0, std::min(1.0, v));
        
        int pixel_x = (int)(u * (texture_image->width() - 1));
        int pixel_y = (int)((1.0 - v) * (texture_image->height() - 1));
        
        pixel_x = std::max(0, std::min((int)texture_image->width() - 1, pixel_x));
        pixel_y = std::max(0, std::min((int)texture_image->height() - 1, pixel_y));
        
        bitmap_image::rgb_t pixel;
        texture_image->get_pixel(pixel_x, pixel_y, pixel);
        
        return Color(pixel.red / 255.0, pixel.green / 255.0, pixel.blue / 255.0);
    }
    
    void loadTextureToGL() {
        if (!texture_image) {
            std::cout << "No texture image to load to OpenGL!" << std::endl;
            return;
        }
        
        if (texture_loaded_to_gl) {
            glDeleteTextures(1, &texture_id);
        }
        
        glGenTextures(1, &texture_id);
        glBindTexture(GL_TEXTURE_2D, texture_id);
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        
        int width = texture_image->width();
        int height = texture_image->height();
        unsigned char* data = new unsigned char[width * height * 3];
        
        std::cout << "Loading texture to OpenGL: " << width << "x" << height << std::endl;
        
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                bitmap_image::rgb_t pixel;
                texture_image->get_pixel(x, y, pixel);
                int idx = (y * width + x) * 3;
                data[idx] = pixel.red;
                data[idx + 1] = pixel.green;
                data[idx + 2] = pixel.blue;
            }
        }
        
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
        
        GLenum error = glGetError();
        if (error != GL_NO_ERROR) {
            std::cout << "OpenGL texture loading error: " << error << std::endl;
        } else {
            std::cout << "OpenGL texture loaded successfully!" << std::endl;
        }
        
        delete[] data;
        
        texture_loaded_to_gl = true;
    }
    
public:
    double floor_width, tile_width;  // Floor dimensions
    
    // Constructor/Destructor
    Floor(double floor_width, double tile_width)
        : Object(Vector3D(-floor_width / 2.0, -floor_width / 2.0, 0.0)),
          floor_width(floor_width),
          tile_width(tile_width),
          texture_image(nullptr),
          use_texture(false),
          texture_id(0),
          texture_loaded_to_gl(false) {}
    
    ~Floor() {
        if (texture_image) {
            delete texture_image;
        }
        if (texture_loaded_to_gl) {
            glDeleteTextures(1, &texture_id);
        }
    }
    
    // Overridden virtual methods from Object base class
    void draw() const override {
        double cur_x = -floor_width / 2.0;
        double y_start = -floor_width / 2.0;
        int tile_count = floor_width / tile_width;

        glPushMatrix();
        {
            if (use_texture && texture_image) {
                if (!texture_loaded_to_gl) {
                    const_cast<Floor*>(this)->loadTextureToGL();
                }
                
                if (texture_loaded_to_gl) {
                    glEnable(GL_TEXTURE_2D);
                    glBindTexture(GL_TEXTURE_2D, texture_id);
                    glColor3f(1.0, 1.0, 1.0);
                    
                    for (int i = 0; i < tile_count; i++) {
                        double cur_y = y_start;
                        for (int j = 0; j < tile_count; j++) {
                            glBegin(GL_QUADS);
                            {
                                glTexCoord2f(0.0, 0.0);
                                glVertex3f(cur_x, cur_y, 0.0);
                                glTexCoord2f(1.0, 0.0);
                                glVertex3f(cur_x + tile_width, cur_y, 0.0);
                                glTexCoord2f(1.0, 1.0);
                                glVertex3f(cur_x + tile_width, cur_y + tile_width, 0.0);
                                glTexCoord2f(0.0, 1.0);
                                glVertex3f(cur_x, cur_y + tile_width, 0.0);
                            }
                            glEnd();
                            cur_y += tile_width;
                        }
                        cur_x += tile_width;
                    }
                    
                    glDisable(GL_TEXTURE_2D);
                } else {
                    glColor3f(0.7, 0.5, 0.3);
                    for (int i = 0; i < tile_count; i++) {
                        double cur_y = y_start;
                        for (int j = 0; j < tile_count; j++) {
                            glBegin(GL_QUADS);
                            {
                                glVertex3f(cur_x, cur_y, 0.0);
                                glVertex3f(cur_x + tile_width, cur_y, 0.0);
                                glVertex3f(cur_x + tile_width, cur_y + tile_width, 0.0);
                                glVertex3f(cur_x, cur_y + tile_width, 0.0);
                            }
                            glEnd();
                            cur_y += tile_width;
                        }
                        cur_x += tile_width;
                    }
                }
            } else {
                for (int i = 0; i < tile_count; i++) {
                    double cur_y = y_start;
                    for (int j = 0; j < tile_count; j++) {
                        if ((i + j) % 2 == 0) glColor3f(0, 0, 0);
                        else glColor3f(1, 1, 1);
                        glBegin(GL_QUADS);
                        {
                            glVertex3f(cur_x, cur_y, 0.0);
                            glVertex3f(cur_x + tile_width, cur_y, 0.0);
                            glVertex3f(cur_x + tile_width, cur_y + tile_width, 0.0);
                            glVertex3f(cur_x, cur_y + tile_width, 0.0);
                        }
                        glEnd();
                        cur_y += tile_width;
                    }
                    cur_x += tile_width;
                }
            }
        }
        glPopMatrix();
    }
    
    Vector3D get_normal(const Vector3D& point) const override { 
        return Vector3D(0, 0, 1); 
    }
    
    Color get_color_at(const Vector3D& pt) const override {
        if (use_texture && texture_image) {
            double tile_x = pt.x - reference_point.x;
            double tile_y = pt.y - reference_point.y;
            
            int tile_i = (int)floor(tile_x / tile_width);
            int tile_j = (int)floor(tile_y / tile_width);
            
            double local_x = tile_x - tile_i * tile_width;
            double local_y = tile_y - tile_j * tile_width;
            
            double u = local_x / tile_width;
            double v = local_y / tile_width;
            
            u = std::max(0.0, std::min(1.0, u));
            v = std::max(0.0, std::min(1.0, v));
            
            return sampleTexture(u, v);
        } else {
            int i = (pt.x - reference_point.x) / tile_width;
            int j = (pt.y - reference_point.y) / tile_width;
            if ((i + j) % 2 == 0) return Color(0, 0, 0);
            return Color(1, 1, 1);
        }
    }
    
    double find_ray_intersection(Ray ray) const override {
        Vector3D normal = get_normal(reference_point);
        double denom = normal.dot(ray.dir);
        if (fabs(denom) < EPS) return -1.0;
        double t = -(normal.dot(ray.origin) - normal.dot(reference_point)) / denom;

        Vector3D intersection_point = ray.origin + ray.dir * t;
        if (intersection_point.x < reference_point.x ||
            intersection_point.x > reference_point.x + floor_width ||
            intersection_point.y < reference_point.y ||
            intersection_point.y > reference_point.y + floor_width)
            return -1.0;
        return t;
    }
    
    void print() const override {
        std::cout << "Floor at (" << reference_point.x << ", " << reference_point.y
                  << ", " << reference_point.z << ") with floor width "
                  << floor_width << " and tile width " << tile_width << std::endl;
    }
    
    // Texture management
    bool loadTexture(const std::string& filename) {
        if (texture_image) {
            delete texture_image;
        }
        
        texture_image = new bitmap_image(filename);
        if (!(*texture_image)) {
            delete texture_image;
            texture_image = nullptr;
            std::cerr << "Error loading texture: " << filename << std::endl;
            return false;
        }
        
        texture_loaded_to_gl = false;
        
        std::cout << "Texture loaded: " << filename << " ("
                  << texture_image->width() << "x" << texture_image->height() << ")"
                  << std::endl;
        return true;
    }
    
    void setTextureMode(bool enable) {
        use_texture = enable && (texture_image != nullptr);
    }
    
    bool getTextureMode() const {
        return use_texture;
    }
};


class Sphere : public Object {
public:
    double radius;  // Sphere radius
    
    // Constructor
    Sphere(const Vector3D& center, double radius)
        : Object(center), radius(radius) {}
    
    // Overridden virtual methods from Object base class
    void draw() const override {
        glColor3f(color.r, color.g, color.b);
        glPushMatrix();
        glTranslatef(reference_point.x, reference_point.y, reference_point.z);
        glutSolidSphere(radius, 50, 50);
        glPopMatrix();
    }
    
    Vector3D get_normal(const Vector3D& point) const override {
        return (point - reference_point).normalize();
    }
    
    double find_ray_intersection(Ray ray) const override {
        Vector3D center_to_ray_origin = ray.origin - reference_point;

        double a = 1.0;
        double b = 2 * ray.dir.dot(center_to_ray_origin);
        double c = center_to_ray_origin.dot(center_to_ray_origin) - radius * radius;

        double discriminant = b * b - 4 * a * c;
        if (discriminant < 0) return -1.0;

        double t_minus = (-b - sqrt(discriminant)) / (2 * a);
        double t_plus = (-b + sqrt(discriminant)) / (2 * a);

        if (t_minus < 0 && t_plus < 0) return -1.0;
        if (t_minus < 0) return t_plus;
        if (t_plus < 0) return t_minus;
        return std::min(t_minus, t_plus);
    }
    
    void print() const override {
        std::cout << "Sphere at (" << reference_point.x << ", " << reference_point.y
                  << ", " << reference_point.z << ") with radius " << radius
                  << std::endl;
    }
};


class Triangle : public Object {
public:
    Vector3D a, b, c;  // Triangle vertices
    
    // Constructor
    Triangle(const Vector3D& a, const Vector3D& b, const Vector3D& c)
        : a(a), b(b), c(c) {}
    
    // Overridden virtual methods from Object base class
    void draw() const override {
        glColor3f(color.r, color.g, color.b);
        glBegin(GL_TRIANGLES);
        {
            glVertex3f(a.x, a.y, a.z);
            glVertex3f(b.x, b.y, b.z);
            glVertex3f(c.x, c.y, c.z);
        }
        glEnd();
    }
    
    double find_ray_intersection(Ray ray) const override {
        auto determinant = [](const double (&matrix)[3][3]) -> double {
            return matrix[0][0] *
                       (matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1]) -
                   matrix[0][1] *
                       (matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0]) +
                   matrix[0][2] *
                       (matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0]);
        };

        double beta_matrix[3][3] = {{a.x - ray.origin.x, a.x - c.x, ray.dir.x},
                                    {a.y - ray.origin.y, a.y - c.y, ray.dir.y},
                                    {a.z - ray.origin.z, a.z - c.z, ray.dir.z}};

        double gamma_matrix[3][3] = {{a.x - b.x, a.x - ray.origin.x, ray.dir.x},
                                     {a.y - b.y, a.y - ray.origin.y, ray.dir.y},
                                     {a.z - b.z, a.z - ray.origin.z, ray.dir.z}};

        double t_matrix[3][3] = {{a.x - b.x, a.x - c.x, a.x - ray.origin.x},
                                 {a.y - b.y, a.y - c.y, a.y - ray.origin.y},
                                 {a.z - b.z, a.z - c.z, a.z - ray.origin.z}};

        double A_matrix[3][3] = {{a.x - b.x, a.x - c.x, ray.dir.x},
                                 {a.y - b.y, a.y - c.y, ray.dir.y},
                                 {a.z - b.z, a.z - c.z, ray.dir.z}};

        double A_det = determinant(A_matrix);
        double beta = determinant(beta_matrix) / A_det;
        double gamma = determinant(gamma_matrix) / A_det;
        double t = determinant(t_matrix) / A_det;

        if (beta + gamma < 1 && beta > 0 && gamma > 0 && t > 0) return t;
        return -1.0;
    }
    
    Vector3D get_normal(const Vector3D& point) const override {
        return (b - a).cross(c - a).normalize();
    }
    
    void print() const override {
        std::cout << "Triangle with vertices " << a << ", " << b << ", " << c
                  << std::endl;
    }
};


class GeneralQuadraticSurface : public Object {
public:
    // Quadratic equation coefficients
    double A, B, C, D, E, F, G, H, I, J;
    
    // Bounding box dimensions (0 means no clipping along that dimension)
    double length, width, height;
    
    // Constructor
    GeneralQuadraticSurface(double A, double B, double C,
                            double D, double E, double F,
                            double G, double H, double I,
                            double J, const Vector3D& ref,
                            double l, double w, double h)
        : Object(ref),
          A(A),
          B(B),
          C(C),
          D(D),
          E(E),
          F(F),
          G(G),
          H(H),
          I(I),
          J(J),
          length(l),
          width(w),
          height(h) {}
    
    // Overridden virtual methods from Object base class
    void draw() const override {}
    
    double find_ray_intersection(Ray ray) const override {
        double a = A * ray.dir.x * ray.dir.x + B * ray.dir.y * ray.dir.y +
                   C * ray.dir.z * ray.dir.z + D * ray.dir.x * ray.dir.y +
                   E * ray.dir.y * ray.dir.z + F * ray.dir.z * ray.dir.x;
        double b = 2 * A * ray.origin.x * ray.dir.x +
                   2 * B * ray.origin.y * ray.dir.y +
                   2 * C * ray.origin.z * ray.dir.z +
                   D * (ray.origin.x * ray.dir.y + ray.origin.y * ray.dir.x) +
                   E * (ray.origin.y * ray.dir.z + ray.origin.z * ray.dir.y) +
                   F * (ray.origin.z * ray.dir.x + ray.origin.x * ray.dir.z) +
                   G * ray.dir.x + H * ray.dir.y + I * ray.dir.z;
        double c =
            A * ray.origin.x * ray.origin.x + B * ray.origin.y * ray.origin.y +
            C * ray.origin.z * ray.origin.z + D * ray.origin.x * ray.origin.y +
            E * ray.origin.y * ray.origin.z + F * ray.origin.z * ray.origin.x +
            G * ray.origin.x + H * ray.origin.y + I * ray.origin.z + J;

        auto valid = [&](double t) {
            Vector3D intersection_point = ray.origin + ray.dir * t;
            if (fabs(length) > EPS &&
                (intersection_point.x < reference_point.x - EPS ||
                 intersection_point.x > reference_point.x + length + EPS))
                return false;
            if (fabs(width) > EPS &&
                (intersection_point.y < reference_point.y - EPS ||
                 intersection_point.y > reference_point.y + width + EPS))
                return false;
            if (fabs(height) > EPS &&
                (intersection_point.z < reference_point.z - EPS ||
                 intersection_point.z > reference_point.z + height + EPS))
                return false;
            return true;
        };

        double discriminant = b * b - 4 * a * c;
        if (discriminant < 0) return -1.0;
        double t_minus = (-b - sqrt(discriminant)) / (2 * a);
        double t_plus = (-b + sqrt(discriminant)) / (2 * a);

        if (t_minus < 0) {
            if (t_plus < 0) return -1.0;
            return valid(t_plus) ? t_plus : -1.0;
        } else {
            if (valid(t_minus)) return t_minus;
            if (t_plus < 0) return -1.0;
            return valid(t_plus) ? t_plus : -1.0;
        }
    }
    
    Vector3D get_normal(const Vector3D& point) const override {
        return Vector3D(2 * A * point.x + D * point.y + F * point.z + G,
                      2 * B * point.y + D * point.x + E * point.z + H,
                      2 * C * point.z + E * point.y + F * point.x + I)
            .normalize();
    }
    
    void print() const override {
        std::cout << "General Quadratic Surface at (" << reference_point.x << ", "
                  << reference_point.y << ", " << reference_point.z
                  << ") with length " << length << ", width " << width
                  << ", height " << height << std::endl;
    }
};

#endif