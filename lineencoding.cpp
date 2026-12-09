
#include <iostream>
#include <cstring>

using namespace std;

void display(char level[], int count)
{
    cout << "\n";

    for (int i = 0; i < count; i++)
    {
        if (i > 0 && level[i] != level[i - 1])
            cout << "|";

        if (level[i] == 'H')
            cout << "----";
        else if (level[i] == 'L')
            cout << "____";
        else
            cout << "....";
    }

    cout << endl;
}

void unipolar(char s[], int len)
{
    char level[100];

    for (int i = 0; i < len; i++)
        level[i] = (s[i] == '1') ? 'H' : 'Z';

    display(level, len);
}

void polar(char s[], int len)
{
    char level[100];

    for (int i = 0; i < len; i++)
        level[i] = (s[i] == '1') ? 'H' : 'L';

    display(level, len);
}

void nrzi(char s[], int len)
{
    char level[100];
    char current = 'L';

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '1')
            current = (current == 'H') ? 'L' : 'H';

        level[i] = current;
    }

    display(level, len);
}

void bipolar(char s[], int len)
{
    char level[100];
    char current = 'L';

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '1')
        {
            current = (current == 'H') ? 'L' : 'H';
            level[i] = current;
        }
        else
        {
            level[i] = 'Z';
        }
    }

    display(level, len);
}

void manchester(char s[], int len)
{
    char level[100];

    int k = 0;

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '0')
        {
            level[k++] = 'H';
            level[k++] = 'L';
        }
        else
        {
            level[k++] = 'L';
            level[k++] = 'H';
        }
    }

    display(level, k);
}

void differential(char s[], int len)
{
    char level[100];
    char current = 'H';

    int k = 0;

    for (int i = 0; i < len; i++)
    {
        if (s[i] == '0')
            current = (current == 'H') ? 'L' : 'H';

        level[k++] = current;

        current = (current == 'H') ? 'L' : 'H';

        level[k++] = current;
    }

    display(level, k);
}

int main()
{
    char s[20];
    int choice;

    cout << "\n--- LINE ENCODING ---\n";
    cout << "1. Unipolar NRZ\n";
    cout << "2. Polar NRZ-L\n";
    cout << "3. NRZ-I\n";
    cout << "4. Bipolar AMI\n";
    cout << "5. Manchester\n";
    cout << "6. Differential Manchester\n";

    cout << "\nEnter choice: ";
    cin >> choice;

    cout << "Enter binary string: ";
    cin >> s;

    int len = strlen(s);

    if (len == 0 || len > 12)
    {
        cout << "Invalid length!";
        return 0;
    }

    for (int i = 0; i < len; i++)
    {
        if (s[i] != '0' && s[i] != '1')
        {
            cout << "Invalid binary string!";
            return 0;
        }
    }

    cout << "\nInput: " << s << endl;

    switch (choice)
    {
    case 1:
        unipolar(s, len);
        break;
    case 2:
        polar(s, len);
        break;
    case 3:
        nrzi(s, len);
        break;
    case 4:
        bipolar(s, len);
        break;
    case 5:
        manchester(s, len);
        break;
    case 6:
        differential(s, len);
        break;

    default:
        cout << "Invalid choice!";
    }

    return 0;
}


/*
1. Uniploar - Only above origin and 0 is low , 1 is high 
2. Polar NRZ-L - 0 is -1 , 1 is 1
3. NRZ-I - Only 1chnages polairty
4. Bipolar AMI - 
5. Manchester - 0 is high , 1 is low
6. Diff - 0 is low only at start and then every coming 0 changes polarity
*/