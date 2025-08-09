#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <vector>
#include <iostream>

const int WIDTH = 600;
const int HEIGHT = 600;
const float BH_RADIUS = 0.1f;

struct Ray {
    float x, y, dx, dy;
    std::vector<std::pair<float, float>> trail;
};

bool rays_active = true;

// Toggle rays_active on mouse button press
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        rays_active = !rays_active;
        std::cout << (rays_active ? "Rays started\n" : "Rays stopped\n");
    }
}

// Smooth bending: gravitational acceleration + repulsive near event horizon
void bendRay(Ray &ray, float dt) {
    float r2 = ray.x * ray.x + ray.y * ray.y;
    float r = std::sqrt(r2);

    if (r < BH_RADIUS) {
        // Prevent rays going inside black hole by reflecting velocity outward
        float nx = ray.x / r;
        float ny = ray.y / r;
        float dot = ray.dx * nx + ray.dy * ny;
        ray.dx -= 2 * dot * nx;
        ray.dy -= 2 * dot * ny;
        return;
    }

    // Gravitational acceleration towards origin (inverse square law)
    float force = 0.0008f / r2;

    // Add small repulsive force near BH radius to prevent crashing in
    if (r < BH_RADIUS + 0.05f) {
        force *= -3.0f;  // repulsion to curve rays around BH
    }

    ray.dx -= force * (ray.x / r) * dt;
    ray.dy -= force * (ray.y / r) * dt;

    ray.x += ray.dx * dt;
    ray.y += ray.dy * dt;

    ray.trail.push_back({ray.x, ray.y});
    if (ray.trail.size() > 200) ray.trail.erase(ray.trail.begin());
}

void drawCircle(float cx, float cy, float r) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 100; i++) {
        float angle = i * 2.0f * M_PI / 100;
        glVertex2f(cx + cos(angle) * r, cy + sin(angle) * r);
    }
    glEnd();
}

int main() {
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "CPU Black Hole Lensing", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glewInit();

    glfwSetMouseButtonCallback(window, mouse_button_callback);

    std::vector<Ray> rays;
    int spawnCounter = 0;

    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT);

        if (rays_active) {
            // Spawn new rays every 5 frames
            if (spawnCounter++ % 5 == 0) {
                for (float y = -1.0f; y <= 1.0f; y += 0.1f) {
                    Ray r = {-1.5f, y, 0.005f, 0.0f};
                    rays.push_back(r);
                }
            }

            // Update and draw rays
            for (auto it = rays.begin(); it != rays.end();) {
                bendRay(*it, 1.0f);

                glColor3f(1, 1, 1);
                glBegin(GL_LINE_STRIP);
                for (auto &p : it->trail) {
                    glVertex2f(p.first, p.second);
                }
                glEnd();

                // Remove rays off screen
                if (it->x > 2.0f || it->y > 2.0f || it->y < -2.0f) {
                    it = rays.erase(it);
                } else {
                    ++it;
                }
            }
        } else {
            // If paused, still draw all trails
            glColor3f(1, 1, 1);
            for (auto &ray : rays) {
                glBegin(GL_LINE_STRIP);
                for (auto &p : ray.trail) {
                    glVertex2f(p.first, p.second);
                }
                glEnd();
            }
        }

        // Draw black hole
        glColor3f(1, 0, 0);
        drawCircle(0.0f, 0.0f, BH_RADIUS);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
