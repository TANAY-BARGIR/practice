
#include <stdio.h>
#include <string.h>
#include <graphics.h>
#include <conio.h>

void unipolar(char s[], int len)
{
    int x = 50, high = 200, zero = 300;

    for (int i = 0; i < len; i++)
    {
        int y = (s[i] == '1') ? high : zero;
        line(x, y, x + 40, y);
        x += 40;
    }
}

void polar(char s[], int len)
{
    int x = 50, high = 200, low = 300;

    for (int i = 0; i < len; i++)
    {
        int y = (s[i] == '1') ? high : low;
        line(x, y, x + 40, y);
        x += 40;
    }
}

void nrzi(char s[], int len)
{
    int x = 50, high = 200, low = 300;
    int current = low;

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '1')
            current = (current == high) ? low : high;

        line(x, current, x + 40, current);
        x += 40;
    }
}

void bipolar(char s[], int len)
{
    int x = 50, high = 200, zero = 250, low = 300;
    int current = low;

    for (int i = 0; i < len; i++)
    {
        int y = zero;

        if (s[i] == '1')
        {
            current = (current == high) ? low : high;
            y = current;
        }

        line(x, y, x + 40, y);
        x += 40;
    }
}

void manchester(char s[], int len)
{
    int x = 50, high = 200, low = 300;

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '0')
        {
            line(x, high, x + 20, high);
            line(x + 20, high, x + 20, low);
            line(x + 20, low, x + 40, low);
        }
        else
        {
            line(x, low, x + 20, low);
            line(x + 20, low, x + 20, high);
            line(x + 20, high, x + 40, high);
        }

        x += 40;
    }
}

void differential(char s[], int len)
{
    int x = 50, high = 200, low = 300;
    int current = high;

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '0')
            current = (current == high) ? low : high;

        line(x, current, x + 20, current);

        int next = (current == high) ? low : high;

        line(x + 20, current, x + 20, next);
        line(x + 20, next, x + 40, next);

        current = next;
        x += 40;
    }
}

int main()
{
    int gd = DETECT, gm;
    char s[20];
    int choice;

    printf("\n--- LINE ENCODING ---\n");
    printf("1. Unipolar NRZ\n");
    printf("2. Polar NRZ-L\n");
    printf("3. NRZ-I\n");
    printf("4. Bipolar AMI\n");
    printf("5. Manchester\n");
    printf("6. Differential Manchester\n");

    printf("\nEnter choice: ");
    scanf("%d", &choice);

    printf("Enter binary string: ");
    scanf("%19s", s);

    int len = strlen(s);

    for (int i = 0; i < len; i++)
    {
        if (s[i] != '0' && s[i] != '1')
        {
            printf("Invalid binary string!");
            return 0;
        }
    }

    if (choice < 1 || choice > 6)
    {
        printf("Invalid choice!");
        return 0;
    }

    initgraph(&gd, &gm, "");

    outtextxy(50, 100, "LINE ENCODING");
    outtextxy(50, 130, s);

    switch (choice)
    {
        case 1: unipolar(s, len); break;
        case 2: polar(s, len); break;
        case 3: nrzi(s, len); break;
        case 4: bipolar(s, len); break;
        case 5: manchester(s, len); break;
        case 6: differential(s, len); break;
    }

    getch();
    closegraph();

    return 0;
}
