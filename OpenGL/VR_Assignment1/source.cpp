#include <GL/glut.h>
#include <cmath>
#include <cstring>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// Texture IDs for various celestial textures
GLuint earthTexture, moonTexture, sunTexture, earthDarkTexture, moonDarkTexture;

// Constants and camera settings
const float PI = 3.14159f;
float rotateX = 20.0f, rotateY = -30.0f;
int lastMouseX, lastMouseY;
bool isDragging = false;
float fov = 60.0f;  // Field of view

// Orbital angles and animation controls
float earthOrbitAngle = 0.0f;
float moonOrbitAngle = 0.0f;
float lightOrbitAngle = 0.0f;
float nodeShift = 0.0f;
float eclipseDarkness = 0.0f;
float animationSpeed = 1.0f;
bool isPaused = false;

// Load a texture from file using stb_image
GLuint loadTexture(const char* filename) {
    int width, height, channels;
    unsigned char* data = stbi_load(filename, &width, &height, &channels, 0);
    if (!data) return 0;

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, (channels == 4 ? GL_RGBA : GL_RGB),
        width, height, 0, (channels == 4 ? GL_RGBA : GL_RGB),
        GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return textureID;
}

// Draw on-screen text in 2D overlay
void drawText(float x, float y, const char* text) {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix(); 
    glLoadIdentity();
    gluOrtho2D(0, 1, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glColor3f(1, 1, 1);
    glRasterPos2f(x, y);
    for (const char* c = text; *c; c++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// Draw a tilted orbit ring
void drawOrbit(float radius, float tilt, float r, float g, float b) {
    glDisable(GL_LIGHTING);
    glPushMatrix();
    glRotatef(tilt, 1.0f, 0.0f, 0.0f);  
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 100; ++i) {
        float theta = 2 * PI * i / 100;
        glVertex3f(radius * cos(theta), 0.0f, radius * sin(theta));
    }
    glEnd();
    glPopMatrix();
    glEnable(GL_LIGHTING);
}

// Draw a textured sphere using a GLU quadric
void drawTexturedSphere(GLuint texture, float radius, int slices, int stacks) {
    GLUquadric* quad = gluNewQuadric();
    gluQuadricTexture(quad, GL_TRUE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    gluSphere(quad, radius, slices, stacks);
    glDisable(GL_TEXTURE_2D);
    gluDeleteQuadric(quad);
}

// Draw Earth and Moon with optional eclipse effects and labels
void drawEarthAndMoon(bool lunarEclipse, bool solarEclipse) {
    glPushMatrix();
    glRotatef(23.5f, 1.0f, 0.0f, 0.0f); // Earth's axial tilt
    glRotatef(earthOrbitAngle, 0.0f, 1.0f, 0.0f); // Earth's orbit around Sun
    glTranslatef(1.5f, 0.0f, 0.0f); // Earth orbit radius

    // Earth rendering
    if (solarEclipse) drawTexturedSphere(earthDarkTexture, 0.2f, 40, 40);
    else drawTexturedSphere(earthTexture, 0.2f, 40, 40);

    // Earth label
    glDisable(GL_LIGHTING);
    glRasterPos3f(0.3f, 0.2f, 0.0f);
    for (const char* c = "Earth"; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    glEnable(GL_LIGHTING);

    // Moon transformation
    glPushMatrix();
    glRotatef(5.0f, 0.0f, 0.0f, 1.0f); // Moon's orbital inclination
    glRotatef(moonOrbitAngle, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.5f, 0.0f, 0.0f);
    glRotatef(moonOrbitAngle, 0.0f, 1.0f, 0.0f); // Synchronous rotation

    // Moon rendering
    if (lunarEclipse) drawTexturedSphere(moonDarkTexture, 0.05f, 20, 20);
    else drawTexturedSphere(moonTexture, 0.05f, 20, 20);

    // Moon label
    glDisable(GL_LIGHTING);
    glRasterPos3f(0.1f, 0.05f, 0.0f);
    for (const char* c = "Moon"; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    glEnable(GL_LIGHTING);
    glPopMatrix(); // End Moon

    // Draw ascending (N1) and descending (N2) nodes
    glPushMatrix();
    glRotatef(5.0f, 0.0f, 0.0f, 1.0f); // Moon orbital plane

    // N1 node
    glPushMatrix();
    glTranslatef(0.5f, 0.0f, 0.0f);
    glColor3f(1.0f, 1.0f, 0.0f);  // Yellow
    glutSolidSphere(0.01f, 10, 10);
    glDisable(GL_LIGHTING);
    glRasterPos3f(0.52f, 0.02f, 0.0f);
    for (const char* c = "N1"; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    // N2 node
    glPushMatrix();
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(0.5f, 0.0f, 0.0f);
    glColor3f(1.0f, 1.0f, 0.0f);
    glutSolidSphere(0.01f, 10, 10);
    glDisable(GL_LIGHTING);
    glRasterPos3f(0.52f, -0.02f, 0.0f);
    for (const char* c = "N2"; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    glPopMatrix(); // End node orbit
    glPopMatrix(); // End Earth
}

// Render the full scene
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();
    gluLookAt(0.0, 0.0, 5.5, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0);

    glRotatef(rotateX, 1.0, 0.0, 0.0);
    glRotatef(rotateY, 0.0, 1.0, 0.0);

    // Dynamic light position (Sun)
    float lightX = 2.0f * cos(lightOrbitAngle * PI / 180.0f);
    float lightZ = 2.0f * sin(lightOrbitAngle * PI / 180.0f);
    GLfloat lightPos[] = { lightX, 0.0f, lightZ, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // Draw Sun
    glPushMatrix();
    drawTexturedSphere(sunTexture, 0.3f, 50, 50);
    glPopMatrix();

    // Sun label
    glDisable(GL_LIGHTING);
    glRasterPos3f(0.4f, 0.2f, 0.0f);
    for (const char* c = "Sun"; *c; c++) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    glEnable(GL_LIGHTING);

    // Orbits
    drawOrbit(1.5f, 0.0f, 1.0f, 1.0f, 1.0f);       // Ecliptic
    drawOrbit(1.5f, 23.5f, 1.0f, 1.0f, 1.0f);     // Tilted Earth orbit

    // Eclipse checks
    float earthX = 1.5f * cos(earthOrbitAngle * PI / 180.0f);
    float moonX = earthX + 0.5f * cos(moonOrbitAngle * PI / 180.0f);
    bool lunarEclipse = fabs(earthX) < 0.1f;
    bool solarEclipse = fabs(moonX) < 0.1f;

    // Smooth eclipse transition
    float targetDarkness = (lunarEclipse || solarEclipse) ? 1.0f : 0.0f;
    eclipseDarkness += (targetDarkness - eclipseDarkness) * 0.1f;

    // Eclipse messages
    if (solarEclipse)
        drawText(0.75f, 0.95f, "Solar Eclipse");
    else if (lunarEclipse)
        drawText(0.75f, 0.95f, "Lunar Eclipse");

    drawEarthAndMoon(lunarEclipse, solarEclipse);
    glutSwapBuffers();
}

// Timer callback to update positions
void update(int value) {
    if (!isPaused) {
        earthOrbitAngle += 0.5f * animationSpeed;
        moonOrbitAngle += 2.0f * animationSpeed;
        lightOrbitAngle += 0.3f * animationSpeed;
        nodeShift += 0.02f * animationSpeed;

        // Wrap angles
        if (earthOrbitAngle > 360.0f) earthOrbitAngle -= 360.0f;
        if (moonOrbitAngle > 360.0f) moonOrbitAngle -= 360.0f;
        if (lightOrbitAngle > 360.0f) lightOrbitAngle -= 360.0f;
        if (nodeShift > 360.0f) nodeShift -= 360.0f;
    }

    glutPostRedisplay();
    glutTimerFunc(33, update, 0); // ~30 FPS
}

// Handle window resizing
void reshape(int w, int h) {
    if (h == 0) h = 1;
    float aspect = (float)w / h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, aspect, 1.0, 100.0);
    glMatrixMode(GL_MODELVIEW);
}

// Mouse interaction (orbit rotation)
void mouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        isDragging = (state == GLUT_DOWN);
        lastMouseX = x;
        lastMouseY = y;
    }
}

void mouseMotion(int x, int y) {
    if (isDragging) {
        rotateY += (x - lastMouseX) * 0.5f;
        rotateX += (y - lastMouseY) * 0.5f;
        lastMouseX = x;
        lastMouseY = y;
        glutPostRedisplay();
    }
}

// Keyboard controls
void keyboard(unsigned char key, int, int) {
    if (key == 'f' && fov > 10.0f) fov -= 5.0f;            // Zoom in
    else if (key == 'r' && fov < 120.0f) fov += 5.0f;      // Zoom out
    else if (key == 's') animationSpeed *= 1.2f;           // Speed up
    else if (key == 'w') animationSpeed *= 0.8f;           // Slow down
    else if (key == 'x') isPaused = true;                  // Pause
    else if (key == 'p') isPaused = false;                 // Resume

    reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glutPostRedisplay();
}

// Initialize lighting and material properties
void initLighting() {
    GLfloat ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat diffuse[] = { 1.0f, 1.0f, 0.9f, 1.0f };
    GLfloat specular[] = { 1.0f, 1.0f, 0.9f, 1.0f };

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_NORMALIZE);
}

// Initialization: textures, OpenGL states
void init() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glEnable(GL_CULL_FACE);
    glClearColor(0.0f, 0.0f, 0.05f, 1.0f); // Night sky background
    initLighting();

    // Load textures
    sunTexture = loadTexture("sun.jpg");
    earthTexture = loadTexture("earth.jpg");
    earthDarkTexture = loadTexture("earth_dark.jpg");
    moonTexture = loadTexture("moon.jpg");
    moonDarkTexture = loadTexture("moon_dark.jpg");
}

// Main program entry point
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1000, 800);
    glutCreateWindow("Sun Earth Moon Orbit System");

    init();
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouseButton);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(33, update, 0);
    glutMainLoop();
    return 0;
}
