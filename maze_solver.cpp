// Maze Solver with Default Functions and Vars

// Variables
int fdist;
int ldist;
int rdist;
pile path; // 1=Right, 2=Forward, 3=Left

// Constants
const int WALL = 20;
const int STEP = 600;

void read() {
    // Update default vars
    fdist = pulseIn(3, 1, 30000) * 0.034 / 2;
    ldist = pulseIn(5, 1, 30000) * 0.034 / 2;
    rdist = pulseIn(7, 1, 30000) * 0.034 / 2;
}

void moveStep() {
    forward();
    delay(STEP);
    stop();
    delay(200);
}

void moveBack() {
    backward();
    delay(STEP);
    stop();
    delay(200);
}

bool solve() {
    read();
    
    // Goal Check (Long corridor)
    if (fdist > 100) return true;
    
    // Try Right
    if (rdist > WALL) {
        right(); // 90 deg
        moveStep();
        push(path, 1);
        
        if (solve()) return true;
        
        // Backtrack
        pop(path);
        moveBack();
        left(); // Undo Right
        read();
    }
    
    // Try Forward
    if (fdist > WALL) {
        moveStep();
        push(path, 2);
        
        if (solve()) return true;
        
        // Backtrack
        pop(path);
        moveBack();
        read();
    }
    
    // Try Left
    if (ldist > WALL) {
        left(); // 90 deg
        moveStep();
        push(path, 3);
        
        if (solve()) return true;
        
        // Backtrack
        pop(path);
        moveBack();
        right(); // Undo Left
        read();
    }
    
    return false;
}

void setup() {}

void loop() {
    if (solve()) {
        stop();
        while(true);
    } else {
        stop();
        while(true);
    }
}
