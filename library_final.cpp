// ======================================================
// LIBRARY BOOK TRACKER
// Hybrid CSV + ESP32 Database System
// Fully Commented C++ Program
// ESP32 Integrated on COM3
// ======================================================

#include <iostream>     // For input and output
#include <fstream>      // For file handling
#include <string>       // For string operations
#include <stdio.h>      // For remove() and rename()
#include <windows.h>    // For ESP32 Serial communication

using namespace std;

// ======================================================
// ESP32 CONFIGURATION
// ======================================================
#define COM_PORT  "\\\\.\\\COM3"   // ESP32 connected on COM3
#define SECRET_KEY "AT2606"    // Must match ESP32 code
#define BAUD_RATE  CBR_115200      // Must match Serial.begin(115200)

// ======================================================
// FUNCTION DECLARATIONS
// ======================================================

// Creates CSV file if it does not exist
void initializeDatabase();

// Checks whether entered ID already exists
bool isUnique(string id);

// Adds a new record into CSV file
void appendRecord(string data);

// Searches record by Book ID
void searchByID(string id);

// Updates or deletes a record
void updateRecord(string id, string newData);

// Connects to ESP32 and verifies secret key
// Returns true if key matches, false otherwise
bool verifyESP32Key();

// ======================================================
// FUNCTION: verifyESP32Key()
// PURPOSE : Opens COM3, sends 'R' to ESP32,
//           receives secret key, verifies it
// RETURNS : true if access granted
// ======================================================

bool verifyESP32Key()
{
    cout << "\n[ESP32] Connecting to COM3...\n";

    // Step 1: Open COM3 serial port
    HANDLE hSerial = CreateFile(
        COM_PORT,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );

    // Check if port opened successfully
    if (hSerial == INVALID_HANDLE_VALUE)
    {
        cout << "[ERROR] Cannot open COM3!\n";
        cout << "Make sure ESP32 is plugged in.\n";
        cout << "Close Arduino Serial Monitor if open.\n";
        return false;
    }

    // Step 2: Configure serial port settings
    // Must match ESP32 Serial.begin(115200)
    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(hSerial, &dcbSerialParams);
    dcbSerialParams.BaudRate = BAUD_RATE;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity   = NOPARITY;
    SetCommState(hSerial, &dcbSerialParams);

    // Step 3: Set timeouts so program does not freeze
    COMMTIMEOUTS timeouts = {0};
    timeouts.ReadIntervalTimeout         = 50;
    timeouts.ReadTotalTimeoutConstant    = 3000;
    timeouts.ReadTotalTimeoutMultiplier  = 10;
    timeouts.WriteTotalTimeoutConstant   = 3000;
    timeouts.WriteTotalTimeoutMultiplier = 10;
    SetCommTimeouts(hSerial, &timeouts);

    cout << "[ESP32] Connected. Sending request...\n";

    // Step 4: Send 'R' to ESP32 to request the key
    DWORD bytesWritten;
    char request = 'R';
    WriteFile(hSerial, &request, 1, &bytesWritten, NULL);

    // Step 5: Wait for ESP32 to respond
    Sleep(600);

    // Step 6: Read 10-byte key from ESP32
    char szBuff[11] = {0}; // 10 bytes + null terminator
    DWORD bytesRead;

    cout << "[ESP32] Waiting for key...\n";

    ReadFile(hSerial, szBuff, 10, &bytesRead, NULL);

    // Close serial port after receiving key
    CloseHandle(hSerial);

    // Step 7: Clean received key (remove spaces/newlines)
    string receivedKey(szBuff);
    while (!receivedKey.empty() &&
           (receivedKey[receivedKey.size()-1] == '\r' ||
            receivedKey[receivedKey.size()-1] == '\n' ||
            receivedKey[receivedKey.size()-1] == ' '))
        receivedKey.erase(receivedKey.size()-1);

    cout << "[ESP32] Received Key: " << receivedKey << "\n";

    // Step 8: Verify received key matches secret key
    if (receivedKey == SECRET_KEY)
    {
        cout << "[ESP32] ACCESS GRANTED!\n";
        return true;
    }
    else
    {
        cout << "[ESP32] ACCESS DENIED! Invalid Key.\n";
        return false;
    }
}

// ======================================================
// MAIN FUNCTION
// ======================================================

int main()
{
    int choice;

    // Initialize database file
    initializeDatabase();

    // ======================================================
    // ESP32 KEY VERIFICATION
    // Must pass before accessing the system
    // ======================================================

    cout << "\n====================================\n";
    cout << "       LIBRARY BOOK TRACKER\n";
    cout << "       ESP32 Security Check\n";
    cout << "====================================\n";

    cout << "\nChoose Access Method:\n";
    cout << "1. Verify using ESP32 (COM3)\n";
    cout << "2. Skip ESP32 (Manual Testing)\n";
    cout << "Enter choice: ";

    int accessChoice;
    cin >> accessChoice;
    cin.ignore();

    // If user chose ESP32 verification
    if (accessChoice == 1)
    {
        // Verify ESP32 key
        if (!verifyESP32Key())
        {
            cout << "\nAccess Denied. Exiting program.\n";
            return 1;
        }
    }
    else
    {
        cout << "\n[INFO] Skipping ESP32 check. Manual mode.\n";
    }

    // ======================================================
    // MAIN MENU - Only reached after access granted
    // ======================================================

    do
    {
        cout << "\n====================================\n";
        cout << "       LIBRARY BOOK TRACKER\n";
        cout << "====================================\n";

        cout << "1. Add Book\n";
        cout << "2. Search Book\n";
        cout << "3. Update Book\n";
        cout << "4. Delete Book\n";
        cout << "5. Exit\n";

        cout << "\nEnter Your Choice: ";
        cin >> choice;

        // Clears input buffer
        cin.ignore();

        // ==================================================
        // OPTION 1 : ADD BOOK
        // ==================================================

        if (choice == 1)
        {
            string id;
            string title;
            string author;
            string availability;

            // Taking book details from user
            cout << "\nEnter Book ID: ";
            getline(cin, id);

            // Check duplicate ID
            if (!isUnique(id))
            {
                cout << "Duplicate ID Found!\n";
                continue;
            }

            cout << "Enter Book Title: ";
            getline(cin, title);

            cout << "Enter Author Name: ";
            getline(cin, author);

            cout << "Enter Availability (Available/Issued): ";
            getline(cin, availability);

            // Combine all data into CSV format
            string data =
                id + "," +
                title + "," +
                author + "," +
                availability;

            // Store record into file
            appendRecord(data);

            cout << "\nBook Added Successfully!\n";
        }

        // ==================================================
        // OPTION 2 : SEARCH BOOK
        // ==================================================

        else if (choice == 2)
        {
            string id;

            cout << "\nEnter Book ID to Search: ";
            getline(cin, id);

            // Search record
            searchByID(id);
        }

        // ==================================================
        // OPTION 3 : UPDATE BOOK
        // ==================================================

        else if (choice == 3)
        {
            string id;
            string title;
            string author;
            string availability;

            cout << "\nEnter Book ID to Update: ";
            getline(cin, id);

            // ==========================================
            // SHOW CURRENT RECORD FIRST
            // ==========================================

            ifstream file("data.csv");
            string line;
            bool found = false;

            while (getline(file, line))
            {
                // Find matching ID
                if (line.find(id) == 0)
                {
                    cout << "\n========== CURRENT RECORD ==========\n";
                    cout << line << endl;
                    found = true;
                    break;
                }
            }

            file.close();

            // If record not found
            if (!found)
            {
                cout << "\nRecord Not Found!\n";
                continue;
            }

            // ==========================================
            // TAKE UPDATED DATA
            // ==========================================

            cout << "\nEnter New Title: ";
            getline(cin, title);

            cout << "Enter New Author: ";
            getline(cin, author);

            cout << "Enter New Availability (Available/Issued): ";
            getline(cin, availability);

            // Create updated CSV record
            string newData =
                id + "," +
                title + "," +
                author + "," +
                availability;

            // Update record
            updateRecord(id, newData);

            cout << "\nRecord Updated Successfully!\n";
        }

        // ==================================================
        // OPTION 4 : DELETE BOOK
        // ==================================================

        else if (choice == 4)
        {
            string id;

            cout << "\nEnter Book ID to Delete: ";
            getline(cin, id);

            // Empty newData means delete record
            updateRecord(id, "");

            cout << "\nRecord Deleted Successfully!\n";
        }

        // ==================================================
        // INVALID CHOICE
        // ==================================================

        else if (choice != 5)
        {
            cout << "\nInvalid Choice!\n";
        }

    } while (choice != 5);

    cout << "\nProgram Closed.\n";

    return 0;
}

// ======================================================
// FUNCTION: initializeDatabase()
// PURPOSE : Creates CSV file if missing
// ======================================================

void initializeDatabase()
{
    // Try opening existing file
    ifstream file("data.csv");

    // If file does not exist
    if (!file)
    {
        // Create new file
        ofstream newFile("data.csv");

        // Add CSV headers
        newFile << "ID,Title,Author,Availability\n";

        newFile.close();

        cout << "Database Created Successfully!\n";
    }

    file.close();
}

// ======================================================
// FUNCTION: isUnique()
// PURPOSE : Prevent duplicate Book IDs
// RETURNS : true if unique
// ======================================================

bool isUnique(string id)
{
    ifstream file("data.csv");
    string line;

    // Read file line by line
    while (getline(file, line))
    {
        // Check if ID already exists
        if (line.find(id) == 0)
        {
            file.close();
            return false;
        }
    }

    file.close();
    return true;
}

// ======================================================
// FUNCTION: appendRecord()
// PURPOSE : Add new record to CSV
// ======================================================

void appendRecord(string data)
{
    // Open file in append mode
    ofstream file("data.csv", ios::app);

    // Write new record
    file << data << endl;

    file.close();
}

// ======================================================
// FUNCTION: searchByID()
// PURPOSE : Sequentially search Book ID
// ======================================================

void searchByID(string id)
{
    ifstream file("data.csv");
    string line;
    bool found = false;

    // Read each line from file
    while (getline(file, line))
    {
        // Match ID at beginning of line
        if (line.find(id) == 0)
        {
            cout << "\n========== BOOK FOUND ==========\n";

            // Display complete record
            cout << line << endl;

            found = true;
            break;
        }
    }

    // If no record found
    if (!found)
    {
        cout << "\nRecord Not Found!\n";
    }

    file.close();
}

// ======================================================
// FUNCTION: updateRecord()
// PURPOSE : Update or delete record safely
// METHOD  : Uses temporary file
// ======================================================

void updateRecord(string id, string newData)
{
    // Open original database
    ifstream file("data.csv");

    // Create temporary file
    ofstream temp("temp.csv");

    string line;

    // Read original file line by line
    while (getline(file, line))
    {
        // If matching ID found
        if (line.find(id) == 0)
        {
            // UPDATE RECORD
            if (newData != "")
            {
                temp << newData << endl;
            }
            // DELETE RECORD - skip writing line
        }
        else
        {
            // Copy unchanged record
            temp << line << endl;
        }
    }

    file.close();
    temp.close();

    // Delete old database file
    remove("data.csv");

    // Rename temp file to original file
    rename("temp.csv", "data.csv");
}


