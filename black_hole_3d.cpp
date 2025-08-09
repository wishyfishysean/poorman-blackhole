#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <vector>
#include <iostream>

struct Vec3 {
    float x,y,z;
    Vec3() : x(0),y(0),z(0) {}
    Vec3(float X,float Y,float Z):x(X),y(Y),z(Z){}
    Vec3 operator+(const Vec3& o) const {return Vec3(x+o.x,y+o.y,z+o.z);}
    Vec3 operator-(const Vec3& o) const {return Vec3(x-o.x,y-o.y,z-o.z);}
    Vec3 operator*(float f) const {return Vec3(x*f,y*f,z*f);}
    float dot(const Vec3& o) const {return x*o.x + y*o.y + z*o.z;}
    float length() const {return std::sqrt(x*x + y*y + z*z);}
    Vec3 normalized() const {float l=length();return Vec3(x/l,y/l,z/l);}
};

// Window size
const int WIDTH=800;
const int HEIGHT=600;

const float BH_RADIUS=0.1f;
const float DISC_INNER=0.15f;
const float DISC_OUTER=0.4f;

Vec3 CAM_POS(-2.0f,0.0f,0.5f);
float zoom = 1.0f;
float panX = 0.0f;
float panY = 0.0f;

bool rays_active = true;

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if(button==GLFW_MOUSE_BUTTON_LEFT && action==GLFW_PRESS) {
        rays_active = !rays_active;
        std::cout << (rays_active ? "Rays started\n" : "Rays stopped\n");
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    zoom *= (yoffset > 0) ? 0.9f : 1.1f;
    if(zoom < 0.1f) zoom = 0.1f;
    if(zoom > 5.0f) zoom = 5.0f;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if(action == GLFW_PRESS || action == GLFW_REPEAT) {
        float panStep = 0.1f / zoom;
        if(key == GLFW_KEY_LEFT) panX -= panStep;
        if(key == GLFW_KEY_RIGHT) panX += panStep;
        if(key == GLFW_KEY_UP) panY += panStep;
        if(key == GLFW_KEY_DOWN) panY -= panStep;
    }
}

// Project 3D point to 2D screen coords with zoom & pan
Vec3 project(const Vec3& p) {
    float x = (p.x + panX) * zoom;
    float y = (p.y + panY) * zoom;
    return Vec3(x,y,0);
}

void drawCircle2D(float cx, float cy, float r, int segments=50) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for(int i=0; i<=segments; i++) {
        float a = 2*M_PI*i/segments;
        glVertex2f(cx + cos(a)*r, cy + sin(a)*r);
    }
    glEnd();
}

void drawDisc(float angle) {
    const int segments = 100;
    glBegin(GL_TRIANGLE_STRIP);
    for(int i=0; i<=segments; i++) {
        float a = 2*M_PI*i/segments;
        float cosA = cos(a + angle);
        float sinA = sin(a + angle);

        glVertex2f(cosA*DISC_OUTER, sinA*DISC_OUTER);
        glVertex2f(cosA*DISC_INNER, sinA*DISC_INNER);
    }
    glEnd();
}

struct Ray3D {
    Vec3 pos;
    Vec3 dir;
    std::vector<Vec3> trail;
};

float bendingForce(float r) {
    // More realistic bending force approximation
    // Stronger near BH radius, falls off quickly after
    if (r < BH_RADIUS) return 0; // inside BH no force (reflect handled elsewhere)
    float rs = BH_RADIUS;
    float x = r / rs;
    // Use a softened inverse cube law bending to mimic GR bending stronger near BH
    return 0.002f / (x*x*x);
}

void bendRay3D(Ray3D& ray, float dt) {
    Vec3 toBH = ray.pos * -1.0f;
    float dist = toBH.length();

    if(dist < BH_RADIUS) {
        Vec3 n = ray.pos.normalized();
        float dotp = ray.dir.dot(n);
        ray.dir = ray.dir - n * 2.0f * dotp;
        return;
    }

    float force = bendingForce(dist);
    Vec3 acc = toBH.normalized() * force * dt;

    ray.dir = ray.dir + acc;
    ray.dir = ray.dir.normalized();

    ray.pos = ray.pos + ray.dir * dt;
    ray.trail.push_back(ray.pos);
    if(ray.trail.size() > 200) ray.trail.erase(ray.trail.begin());
}

// Simple shading: color brightness based on bending force magnitude
void setRayColor(float bendingForceMagnitude) {
    float brightness = std::min(1.0f, bendingForceMagnitude * 200.0f);
    glColor3f(brightness, brightness * 0.7f, 1.0f - brightness * 0.5f);
}

int main() {
    if(!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "3D Black Hole with Zoom & Pan", NULL, NULL);
    if(!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glewInit();

    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    std::vector<Ray3D> rays;
    int spawnCounter = 0;
    float discRotation = 0.0f;

    while(!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT);

        glLoadIdentity();

        // Draw black hole
        glColor3f(1,0,0);
        Vec3 bh2d = project(Vec3(0,0,0));
        drawCircle2D(bh2d.x, bh2d.y, BH_RADIUS * zoom);

        // Draw disc
        glColor3f(1,1,1);
        // We draw disc in 2D, apply rotation angle
        // with zoom & pan applied in project()
        drawDisc(discRotation);

        if(rays_active) {
            if(spawnCounter++ % 5 == 0) {
                for(float y=-0.5f; y<=0.5f; y+=0.1f) {
                    Vec3 startPos = CAM_POS;
                    Vec3 dir = Vec3(1.0f, y, 0).normalized();
                    rays.push_back({startPos, dir});
                }
            }

            for(auto it=rays.begin(); it!=rays.end();) {
                bendRay3D(*it, 1.0f);

                // Color ray by bending force at last pos
                float bf = bendingForce(it->pos.length());
                setRayColor(bf);

                glBegin(GL_LINE_STRIP);
                for(auto &p : it->trail) {
                    Vec3 proj = project(p);
                    glVertex2f(proj.x, proj.y);
                }
                glEnd();

                Vec3 pos = it->pos;
                if(pos.x > 3.0f || fabs(pos.y) > 3.0f || fabs(pos.z) > 3.0f) {
                    it = rays.erase(it);
                } else {
                    ++it;
                }
            }
        } else {
            glColor3f(1,1,1);
            for(auto &ray : rays) {
                glBegin(GL_LINE_STRIP);
                for(auto &p : ray.trail) {
                    Vec3 proj = project(p);
                    glVertex2f(proj.x, proj.y);
                }
                glEnd();
            }
        }

        discRotation += 0.01f;
        if(discRotation > 2*M_PI) discRotation -= 2*M_PI;

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
