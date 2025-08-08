#include <GL/glut.h>
#include <ctime>
#include <cmath>

#define PI 3.14159265358979323846

GLfloat circleSize = 0.6f;

void drawCircle(float radius) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 360; i++) {
        float theta = i * PI / 180.0;
        glVertex2f(radius * cos(theta), radius * sin(theta));
    }
    glEnd();
}

void drawMarkerLines() {
    for (int i = 0; i < 60; i++) {
        float angle = i * 6 * PI / 180.0;
        float x1 = cos(angle)*circleSize*0.95;
        float y1 = sin(angle)*circleSize*0.95;

        float x2 = (i % 5 == 0) ? 0.85f * x1 : 0.93f * x1;
        float y2 = (i % 5 == 0) ? 0.85f * y1 : 0.93f * y1;

        glLineWidth((i % 5 == 0) ? 2 : 1);
        glBegin(GL_LINES);
        glVertex2f(x1, y1);
        glVertex2f(x2, y2);
        glEnd();
    }
}

void drawSquare(GLfloat x, GLfloat y, GLfloat size) {
    glBegin(GL_QUADS);
    glVertex2f(x - size/2, y - size/2);
    glVertex2f(x + size/2, y - size/2);
    glVertex2f(x + size/2, y + size/2);
    glVertex2f(x - size/2, y + size/2);
    glEnd();
}

void drawHand(float length, float width, float angleRad, float r, float g, float b) {
    glLineWidth(width);
    glColor3f(r, g, b);
    glBegin(GL_LINES);
    glVertex2f(0, 0);
    glVertex2f(length * cos(angleRad), length * sin(angleRad));
    glEnd();
}

void getSmoothTime(double& hours, double& minutes, double& seconds) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);  

    time_t raw_time = ts.tv_sec;
    struct tm* ltm = localtime(&raw_time);

    seconds = ltm->tm_sec + ts.tv_nsec / 1e9;
    minutes = ltm->tm_min + seconds / 60.0;
    hours   = (ltm->tm_hour % 12) + minutes / 60.0;
}


void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glLoadIdentity();

    double hours, minutes, seconds;
    getSmoothTime(hours, minutes, seconds);

    float secAngle = (90 - seconds * 6)*PI / 180.0;
    float minAngle = (90 - minutes * 6)*PI / 180.0;
    float hourAngle = (90 - hours * 30)*PI / 180.0;

    // Draw clock face
    glColor3f(1, 1, 1);
    drawCircle(circleSize);
    drawMarkerLines();

    // Draw hands
    drawHand(circleSize*0.45f, circleSize*6.0f, hourAngle, 1, 1, 1);
    drawSquare(circleSize*cos(hourAngle), circleSize*sin(hourAngle), circleSize*0.07f);

    drawHand(circleSize*0.65f, circleSize*3.0f, minAngle, 1, 1, 1);
    drawSquare(circleSize*cos(minAngle), circleSize*sin(minAngle), circleSize*0.07f);

    drawHand(circleSize*0.75f, circleSize*1.5f, secAngle, 1, 0, 0);
    drawSquare(circleSize*cos(secAngle), circleSize*sin(secAngle), circleSize*0.07f);

    glutSwapBuffers();
}

void update(int value) {
    glutPostRedisplay();
    glutTimerFunc(1000 / 60, update, 0);
}

void init() {
    glClearColor(0, 0, 0, 1);
    glMatrixMode(GL_PROJECTION);
    gluOrtho2D(-1, 1, -1, 1);
}

int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(600, 600);
    glutCreateWindow("Analog Clock - Task 2");
    init();
    glutDisplayFunc(display);
    glutTimerFunc(0, update, 0);
    glutMainLoop();
    return 0;
}
