#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <atomic>
#include <chrono>
#include <thread>
#include <limits>

enum {
    currentState = 0,
    currentTapeSymbol = 1,
    newState = 2,
    newTapeSymbol = 3,
    direction = 4
};

typedef struct finiteControl {
    char currentState;
    char* tapeHead;
} FC;

typedef struct turingMachine {
    std::string statesSet;
    std::string tapeSymbolsSet;
    const std::string inputSymbolSet{ "01" };
} TM;

void clearCinBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

void readCin(std::atomic<bool>& run) {
    std::string buffer;
    std::getline(std::cin, buffer);

    if (&buffer) { // buffer to type anything into, hit enter, and stop current program
        run.store(false);
    }
}

void computeOnInput(const std::string& input, TM& turingMachine, std::vector<std::string>& delta) {
    std::string tape(input.size() * 10, 'B');
    FC finiteControl{ turingMachine.statesSet[0], &(tape[tape.size() / 2]) };

    // copy input to initial tape
    for (char symbol : input) {
        *(finiteControl.tapeHead) = symbol;
        finiteControl.tapeHead++;
    }
    char* strEnd{ &(tape[(tape.size() / 2) + input.size()]) };
    char* strStart{ &(tape[tape.size() / 2]) };
    finiteControl.tapeHead = &(tape[tape.size() / 2]);


    bool nullReached{ false };
    // start interrupt thread
    std::atomic<bool> run(true);
    std::thread interruptThread(readCin, std::ref(run));
    while (run.load()) {
        // output current ID in TM
        std::string ID{ tape.substr((strStart - &(tape[0])), (strEnd - strStart)) };
        std::string state{ '[', finiteControl.currentState, ']' };
        ID.insert((finiteControl.tapeHead - strStart), state);
        std::cout << ID << '\n';

        if (finiteControl.currentState == 'f') {
            std::cout << "String " << input << " has been accepted into the language! Press Enter";
            run.store(false);
            interruptThread.join();
            std::cout << "\nType anything then Enter to continue. ";
            return;
        }

        if (nullReached) {
            std::cout << "String " << input << " has not been accepted. Press Enter";
            run.store(false);
            interruptThread.join();
            std::cout << "\nType anything then Enter to continue. ";
            return;
        }

        // if tape is too close to beginning or end of container string, copy entire tape onto new tape
        // and preserve relative positions of everything
        if (finiteControl.tapeHead == &(tape[tape.size() - 1]) || finiteControl.tapeHead == &(tape[0])) {
            size_t oldTapeSize{ tape.size() };
            long int headOffset{ finiteControl.tapeHead - &(tape[0]) };
            long int startOffset{ strStart - &(tape[0]) };
            long int endOffset{ strEnd - &(tape[0]) };

            std::string tempTape(tape.size() * 2, 'B'); 
            tempTape.insert(tape.size(), tape); 
            tape = std::move(tempTape);
            strStart = &(tape[oldTapeSize + startOffset]);
            strEnd = &(tape[oldTapeSize + endOffset]);
            finiteControl.tapeHead = &(tape[oldTapeSize + headOffset]);
        }
        
        // process the actual symbol being seen by the TM
        for (std::string& move : delta) {
            if ((finiteControl.currentState == move[currentState]) && 
                (*(finiteControl.tapeHead) == move[currentTapeSymbol])) {
                    finiteControl.currentState = move[newState];
                    *(finiteControl.tapeHead) = move[newTapeSymbol];
                    move[direction] == 'R' ? (finiteControl.tapeHead++) : (finiteControl.tapeHead--);
                    // update start and end positions of what's being/has been modified by turing machine
                    if (finiteControl.tapeHead < strStart) 
                        strStart = finiteControl.tapeHead;
                    if (finiteControl.tapeHead > strEnd) 
                        strEnd = finiteControl.tapeHead;
                    break;
            }
            else if (move == "null") {
                nullReached = true;
            }
        }
    }

    interruptThread.join();
    std::cout << "Program was stopped by user during execution. Press Enter to continue.\n";
}

TM makeTM(const std::vector<std::string>& delta) {
    std::string states;
    std::string tapeSymbols;

    for (std::string id : delta) {
        if (states.find(id[currentState]) == std::string::npos)
            states += id[currentState];
        if (states.find(id[newState]) == std::string::npos)
            states += id[newState];
    
        if (tapeSymbols.find(id[currentTapeSymbol]) == std::string::npos)
            tapeSymbols += id[currentTapeSymbol];
        if (tapeSymbols.find(id[newTapeSymbol]) == std::string::npos)
            tapeSymbols += id[newTapeSymbol];
    }

    return { states, tapeSymbols };
}

void outputTMData(const TM& machine, const std::vector<std::string>& delta) {
    std::cout << "\nDelta of TM:\n";
    for (std::string transition : delta) {
        for (char letter : transition) {
            std::cout << letter << ' ';
        }
        std::cout << '\n';
    }

    // "null" is added at the end of every TM's delta as a default dead state to denote that there doesn't
    // exist a transition to move into from whatever current phase the TM is in
    std::cout << "\nTuring Machine States: { ";
    for (char letter : machine.statesSet) {
        std::cout << letter << " ";
    }
    std::cout << "}";

    std::cout << "\nTuring Machine Tape Symbols: { ";
    for (char letter : machine.tapeSymbolsSet) {
        std::cout << letter << " ";
    }
    std::cout << "}";

    std::cout << "\nTuring Machine Valid Input Symbols: { ";
    for (char letter : machine.inputSymbolSet) {
        std::cout << letter << " ";
    }
    std::cout << "}\n\n"; 
}

std::string getTMInput(TM& machine) {
    std::string input;
    bool validInput;
    while (true) {
        std::cout << "Please enter a string you would like to use as input for this Turing Machine: ";
        std::getline(std::cin, input);
        
        for (char letter : input) {
            if (machine.inputSymbolSet.find(letter) == std::string::npos) {
                std::cout << "Input contains a symbol not defined by Turing Machine. Try Again.\n";
                validInput = false;
                break;
            }
            validInput = true;
        }

        if (validInput) 
            break;
        else
            continue;
    }
    return input;
}

std::vector<std::string> makeDelta(std::string& filename) {
    std::vector<std::string> delta;
    std::ifstream program{ filename };
    std::string line;
    if (program.is_open()) {
        while (std::getline(program, line)) {
            if (line[0] == '/' && line[1] == '/') {
                continue;
            }
            if (line[0] < '0' || line[0] > '9') {
                continue;
            }
            
            std::istringstream rule{ line };
            char currentState, currentTapeSymbol, newState, newTapeSymbol, direction;
            rule >> currentState >> currentTapeSymbol >> newState >> newTapeSymbol >> direction;

            std::string transition{ currentState, currentTapeSymbol, newState, newTapeSymbol, direction };
            delta.push_back(transition);
        }
        program.close();
    }
    else {
        std::cout << "\nUnable to open file.\n";
    }
    return delta;
}

int main() {
    std::cout << "This program takes a file in the same directory as this program\n";
    std::cout << "with the rules of the Turing Machine that you would like to run.\n\n";
    std::cout << "The format for the file should be as follows:\nEach line is either blank, ";
    std::cout << "or a comment denoted by \"//\", or a 5-tuple of the following form:\n\n";
    std::cout << "         currentState currentTapeSymbol newState newTapeSymbol direction\n\n";
    std::cout << "Where each element is separated by a space.\n\n";
    std::cout << "IMPORTANT: At any point during your machine's execution,\nyou may type in anything ";
    std::cout << "then hit Enter to immediately stop the machine from executing.\n";
    std::cout << "Once the machine is stopped by you, or enters a halted state, ";
    std::cout << "you will be asked if you would like to try again.\nHere, you can either ";
    std::cout << "type 'y' to be prompted to enter a new input string for the same machine or 'n'";
    std::cout << " to exit the program.\n";
    std::cout << "\nNOTE: If the program seems stuck, it may mistakenly be waiting for user input.\n";
    std::cout << "If this occurs, you can just type in anything then hit Enter to continue along with the program.\n\n\n";
   
    std::string filename;
    while (true) {
        std::cout << "Please input the name of the .txt file containing the program, or type 'exit': ";
        std::getline(std::cin, filename);
        if (filename == "exit") {
            return 0;
        }
        if (filename.find(".txt") != std::string::npos) {
            break;
        }
    }

    std::vector<std::string> delta{ makeDelta(filename) };
    if (delta.empty())
        return 0;
    
    TM machine{ makeTM(delta) };
    std::cout << "Delta successfully constructed!\n";
    outputTMData(machine, delta);

    delta.push_back("null");
    while (true) {
        computeOnInput(getTMInput(machine), machine, delta);
        clearCinBuffer();
        
        std::string userInput;
        while (userInput != "y" && userInput != "n") {

            std::cout << "\nWould you like to try another input (y/n)? ";
            std::getline(std::cin, userInput);
        }
        if (userInput == "y") {
            continue;
        }
        else if (userInput == "n") {
            std::cout << "\nEnding Turing Machine Simulation. Thank you for using this program.\n";
            break;
        }
    }
    return 0;
}