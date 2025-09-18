#include <fstream>
#include <iostream>
#include <unistd.h>

using namespace std;

#define GPIO_PIN "17"

int main() {
    // Export GPIO
    ofstream exportFile("/sys/class/gpio/export");
    if (exportFile.is_open()) {
        exportFile << GPIO_PIN;
        exportFile.close();
    } else {
        cerr << "Error: Cannot export GPIO" << endl;
        return 1;
    }
    usleep(100000); // wait 0.1s

    // Set direction to out
    ofstream dirFile("/sys/class/gpio/gpio" GPIO_PIN "/direction");
    if (dirFile.is_open()) {
        dirFile << "out";
        dirFile.close();
    } else {
        cerr << "Error: Cannot set direction" << endl;
        return 1;
    }

    // Turn LED on
    ofstream valFile("/sys/class/gpio/gpio" GPIO_PIN "/value");
    if (valFile.is_open()) {
        valFile << "1";   // write "0" to turn off
        valFile.close();
    } else {
        cerr << "Error: Cannot set value" << endl;
        return 1;
    }

    cout << "LED on GPIO" << GPIO_PIN << " is ON" << endl;
    return 0;
}

