#include <opencv2/opencv.hpp>
#include <iostream>
#include <chrono>
#include <cmath>
#include <limits>
#include <string>
#include <sstream>

#define NOMINMAX
#include <windows.h>

using namespace cv;
using namespace std;
using namespace std::chrono;

// --- Classe SerialPort (sem alterações) ---
class SerialPort {
private:
    HANDLE hSerial;
    bool connected;

public:
    SerialPort(const char* portName, DWORD baudRate) {
        this->connected = false;
        this->hSerial = CreateFileA(portName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (this->hSerial == INVALID_HANDLE_VALUE) {
            cout << "Erro ao abrir a porta serial " << portName << endl;
            return;
        }

        DCB dcbSerialParams = { 0 };
        dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
        if (!GetCommState(this->hSerial, &dcbSerialParams)) {
            cout << "Erro ao obter o estado da porta serial." << endl;
            return;
        }

        dcbSerialParams.BaudRate = baudRate;
        dcbSerialParams.ByteSize = 8;
        dcbSerialParams.StopBits = ONESTOPBIT;
        dcbSerialParams.Parity = NOPARITY;
        if (!SetCommState(this->hSerial, &dcbSerialParams)) {
            cout << "Erro ao configurar a porta serial." << endl;
            return;
        }

        this->connected = true;
        cout << "Porta serial " << portName << " conectada com sucesso a " << baudRate << " bps." << endl;
    }

    ~SerialPort() {
        if (this->connected) {
            CloseHandle(this->hSerial);
        }
    }

    bool write(const string& data) {
        if (!this->connected) return false;
        DWORD bytesSent;
        // Adiciona um \n para ser mais fácil de ler no microcontrolador
        string data_with_newline = data + "\n";
        return WriteFile(this->hSerial, data_with_newline.c_str(), (DWORD)data_with_newline.length(), &bytesSent, NULL);
    }

    bool isConnected() {
        return this->connected;
    }
};


// --- Funções de Deteção de Objetos (sem alterações) ---
bool getRedObject(Mat imgMask, Point& center) {
    vector<vector<Point>> contours;
    findContours(imgMask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    double maxArea = 0;
    center = Point(0, 0);
    for (auto& contour : contours) {
        double area = contourArea(contour);
        if (area > 300 && area < 10000) {
            Moments M = moments(contour);
            if (M.m00 != 0) {
                Point c(static_cast<int>(M.m10 / M.m00), static_cast<int>(M.m01 / M.m00));
                if (area > maxArea) {
                    maxArea = area;
                    center = c;
                }
            }
        }
    }
    return (maxArea > 0);
}

bool getBlueCircle(Mat imgMask, Point& center, float& radius) {
    vector<vector<Point>> contours;
    findContours(imgMask, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    double maxArea = 0;
    vector<Point> bestContour;

    for (auto& contour : contours) {
        double area = contourArea(contour);
        if (area > 10000) {
            if (area > maxArea) {
                maxArea = area;
                bestContour = contour;
            }
        }
    }

    if (maxArea > 0) {
        Point2f center_float;
        minEnclosingCircle(bestContour, center_float, radius);
        center = Point(static_cast<int>(center_float.x), static_cast<int>(center_float.y));
        return true;
    }

    center = Point(0, 0);
    radius = 0;
    return false;
}


// --- Mouse ---
Point mousePos(0, 0);
bool useMouse = false;

void onMouse(int event, int x, int y, int flags, void* userdata) {
    if (event == EVENT_MOUSEMOVE)
        mousePos = Point(x, y);
}


// --- MAIN ---
int main() {
    bool flipHorizontal = false;
    int flipChoice = -1;

    while (true) {
        cout << "Deseja espelhar a imagem da webcam? (1 = SIM, 0 = NAO): ";
        cin >> flipChoice;
        if (cin.fail() || (flipChoice != 0 && flipChoice != 1)) {
            cout << "Entrada invalida. Digite 0 ou 1.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        else {
            break;
        }
    }
    flipHorizontal = (flipChoice == 1);

    SerialPort serial("\\\\.\\COM3", 250000);
    if (!serial.isConnected()) {
        cout << "Nao foi possivel conectar a porta serial.\n";
    }

    VideoCapture cap(1);
    /*if (!cap.isOpened()) {
        cout << "Tentando camera 0...\n";
        cap.open(0);

        if (!cap.isOpened()) {
            string camera_url = "http://192.168.0.102:4747/video";
            cout << "Tentando DroidCam em: " << camera_url << endl;
            cap.open(camera_url);
        }
    }*/

    if (!cap.isOpened()) {
        cout << "Erro fatal: nenhuma fonte de video encontrada.\n";
        return -1;
    }

    cap.set(cv::CAP_PROP_BUFFERSIZE, 1);

    Mat frame, hsv, maskRed1, maskRed2, maskRed, maskBlue, maskBlueFiltered, result;

    Point tableCenter(0, 0), ballCenter(0, 0);
    float tableRadius = 0;

    auto prevTime = high_resolution_clock::now();
    const int ballRadiusDisplay = 15;

    const double smoothFactor = 0.10;
    double smoothed_vel_x = 0.0, smoothed_vel_y = 0.0;

    // ============================
    // SERVOS — ATUALIZADO PEDIDO
    // ============================
    const Point servo1Pos(44, 110);    // S1
    const Point servo2Pos(-128, -5);   // S2
    const Point servo3Pos(74, -108);   // S3(74, -108)
    // ============================

    const double deadZoneRadius = 30.0;
    int commandToSend = 3;

    namedWindow("Rastreamento", WINDOW_AUTOSIZE);
    setMouseCallback("Rastreamento", onMouse);

    Point prevBallRelPos(0, 0);


    while (true) {
        cap >> frame;
        if (frame.empty()) break;

        if (flipHorizontal) flip(frame, frame, 1);

        result = frame.clone();
        cvtColor(frame, hsv, COLOR_BGR2HSV);

        // --- Máscara vermelha ---
        Scalar lower_red2(170, 120, 120);
        Scalar upper_red2(185, 255, 255);

        // Faixa 2 (vermelho/rosa alto)
        inRange(hsv, lower_red2, upper_red2, maskRed2);
        maskRed =  maskRed2;
        Mat kernel_red = getStructuringElement(MORPH_ELLIPSE, Size(5, 5));
        morphologyEx(maskRed, maskRed, MORPH_OPEN, kernel_red);
        morphologyEx(maskRed, maskRed, MORPH_DILATE, kernel_red);

        // --- Máscara azul ---
        Scalar lower_blue(90, 100, 100), upper_blue(130, 255, 255);
        inRange(hsv, lower_blue, upper_blue, maskBlue);
        Mat kernel_blue = getStructuringElement(MORPH_ELLIPSE, Size(7, 7));
        morphologyEx(maskBlue, maskBlueFiltered, MORPH_OPEN, kernel_blue, Point(-1, -1), 2);
        morphologyEx(maskBlueFiltered, maskBlueFiltered, MORPH_DILATE, kernel_blue, Point(-1, -1), 3);

        bool tableFound = getBlueCircle(maskBlueFiltered, tableCenter, tableRadius);
        bool ballFound = getRedObject(maskRed, ballCenter);

        auto currentTime = high_resolution_clock::now();
        double dt = duration_cast<duration<double>>(currentTime - prevTime).count();
        prevTime = currentTime;

        if (useMouse) {
            ballCenter = mousePos;
            ballFound = true;

            if (!tableFound) {
                tableCenter = Point(frame.cols / 2, frame.rows / 2);
                tableRadius = 200;
                tableFound = true;
            }
        }

        Point ballRelPos(0, 0);
        double vel_x = 0, vel_y = 0;

        if (ballFound && tableFound) {
            ballRelPos.x = ballCenter.x - tableCenter.x;
            ballRelPos.y = ballCenter.y - tableCenter.y;

            if (dt > 0.001) {
                vel_x = (ballRelPos.x - prevBallRelPos.x) / dt;
                vel_y = (ballRelPos.y - prevBallRelPos.y) / dt;
            }

            prevBallRelPos = ballRelPos;
        }

        smoothed_vel_x = smoothed_vel_x * (1 - smoothFactor) + vel_x * smoothFactor;
        smoothed_vel_y = smoothed_vel_y * (1 - smoothFactor) + vel_y * smoothFactor;


        // ============================
        // LÓGICA DE CONTROLE (igual)
        // ============================
        commandToSend = 3;

        if (ballFound && tableFound) {
            double distToCenter = norm(ballRelPos);

            if (distToCenter > deadZoneRadius) {
                double distToServo1 = norm(ballRelPos - servo1Pos);
                double distToServo2 = norm(ballRelPos - servo2Pos);
                double distToServo3 = norm(ballRelPos - servo3Pos);

                double maxDist = distToServo1;
                commandToSend = 0;

                if (distToServo2 > maxDist) {
                    maxDist = distToServo2;
                    commandToSend = 2;
                }

                if (distToServo3 > maxDist) {
                    commandToSend = 1;
                }
            }
        }

        if (serial.isConnected()) {
            serial.write(to_string(commandToSend));
        }

        // ============================
        // Desenhos
        // ============================
        if (tableFound) {
            circle(result, tableCenter, tableRadius, Scalar(255, 100, 0), 2);
            drawMarker(result, tableCenter, Scalar(255, 255, 255), MARKER_CROSS, 15, 2);

            circle(result, tableCenter, deadZoneRadius, Scalar(0, 255, 255), 1);

            Point s1_abs = tableCenter + servo1Pos;
            Point s2_abs = tableCenter + servo2Pos;
            Point s3_abs = tableCenter + servo3Pos;

            circle(result, s1_abs, 10, Scalar(0, 255, 0), (commandToSend == 0 ? -1 : 2));
            putText(result, "S1", s1_abs + Point(12, 5), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 255, 0), 2);

            circle(result, s2_abs, 10, Scalar(255, 255, 0), (commandToSend == 2 ? -1 : 2));
            putText(result, "S2", s2_abs + Point(12, 5), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 255, 0), 2);

            circle(result, s3_abs, 10, Scalar(255, 0, 255), (commandToSend == 1 ? -1 : 2));
            putText(result, "S3", s3_abs + Point(12, 5), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 0, 255), 2);
        }

        if (ballFound) {
            circle(result, ballCenter, ballRadiusDisplay, Scalar(0, 0, 200), -1);
            circle(result, ballCenter, ballRadiusDisplay, Scalar(0, 0, 0), 2);
        }

        if (ballFound && tableFound) {
            line(result, tableCenter, ballCenter, Scalar(0, 255, 255), 2);
        }

        string relPosText = "Rel Pos: " + to_string(ballRelPos.x) + ", " + to_string(ballRelPos.y);
        string velText = "Vel (px/s): " + to_string((int)smoothed_vel_x) + ", " + to_string((int)smoothed_vel_y);
        string cmdText = "Comando: " + to_string(commandToSend);

        putText(result, cmdText, Point(frame.cols - 200, 40), FONT_HERSHEY_SIMPLEX, 0.8,
            (commandToSend == 3 ? Scalar(0, 255, 0) : Scalar(0, 165, 255)), 2);

        putText(result, relPosText, Point(20, 40), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 0), 2);
        putText(result, velText, Point(20, 80), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 0), 2);

        if (useMouse)
            putText(result, "MOUSE MODE", Point(20, 120), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 0, 255), 2);

        imshow("Rastreamento", result);

        char key = (char)waitKey(10);
        if (key == 27) break;
        if (key == 'm') {
            useMouse = !useMouse;
            cout << (useMouse ? "\nModo MOUSE ativado!" : "\nModo CAMERA ativado!") << endl;
        }
    }

    if (serial.isConnected()) {
        serial.write("3");
        cout << "\nEnviando comando 3 (NEUTRO) ao sair.\n";
    }

    return 0;
}
