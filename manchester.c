#include <graphics.h>
#include <conio.h>
#include <string.h>

void manchester(char s[], int len) {
    int x1 = 50; 
    int y_low = 300;   
    int y_high = 200;  
    int pulse_width = 40; 
    int current_y = y_low; 

    for (int i = 0; i < len; i++) {
        if (s[i] == '0') {
            if (current_y != y_high) {
                line(x1, current_y, x1, y_high);
                current_y = y_high;
            }
            line(x1, current_y, x1 + pulse_width, current_y);
            x1 += pulse_width;
            
            line(x1, current_y, x1, y_low);
            current_y = y_low;
            
            line(x1, current_y, x1 + pulse_width, current_y);
            x1 += pulse_width;
        } 
        else {
            if (current_y != y_low) {
                line(x1, current_y, x1, y_low);
                current_y = y_low;
            }
            line(x1, current_y, x1 + pulse_width, current_y);
            x1 += pulse_width;
            
            line(x1, current_y, x1, y_high);
            current_y = y_high;
            
            line(x1, current_y, x1 + pulse_width, current_y);
            x1 += pulse_width;
        }
    }
}

int main() {
    int gd = DETECT, gm;
    initgraph(&gd, &gm, (char*)"");

    char s[] = "0101"; 
    int len = strlen(s);

    outtextxy(50, 150, (char*)"Manchester Encoding for '0101':");
    
    manchester(s, len);

    getch();
    closegraph();
    return 0;
}
