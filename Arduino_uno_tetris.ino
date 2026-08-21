#include <LedControl.h>

// ---------------- MAX7219 ----------------
#define DIN_PIN 11
#define CLK_PIN 13
#define CS_PIN  10

// ---------------- JOYSTICK ----------------
#define JOY_X  A0
#define JOY_Y  A1
#define JOY_SW 2

LedControl matrix = LedControl(DIN_PIN, CLK_PIN, CS_PIN, 1);

// 8x8 game board
byte board[8] = {0};

// Piece types
#define PIECE_I 0
#define PIECE_T 1
#define PIECE_L 2

int pieceType = PIECE_I;
int rotation = 0;

int pieceX = 2;
int pieceY = 0;

unsigned long lastFall = 0;
unsigned long lastMove = 0;
unsigned long lastRotate = 0;

int fallSpeed = 500;

bool lastButton = false;


// =====================================================
// PIECES
// [piece][rotation][block][x/y]
// =====================================================

const int8_t pieces[3][4][4][2] = {

  // ================= I =================
  {
    // Rotation 0
    {
      {0,1},
      {1,1},
      {2,1},
      {3,1}
    },

    // Rotation 1
    {
      {2,0},
      {2,1},
      {2,2},
      {2,3}
    },

    // Rotation 2
    {
      {0,1},
      {1,1},
      {2,1},
      {3,1}
    },

    // Rotation 3
    {
      {2,0},
      {2,1},
      {2,2},
      {2,3}
    }
  },


  // ================= T =================
  {
    // Rotation 0
    {
      {0,1},
      {1,1},
      {2,1},
      {1,0}
    },

    // Rotation 1
    {
      {1,0},
      {1,1},
      {1,2},
      {2,1}
    },

    // Rotation 2
    {
      {0,1},
      {1,1},
      {2,1},
      {1,2}
    },

    // Rotation 3
    {
      {1,0},
      {1,1},
      {1,2},
      {0,1}
    }
  },


  // ================= L =================
  {
    // Rotation 0
    {
      {0,0},
      {0,1},
      {0,2},
      {1,2}
    },

    // Rotation 1
    {
      {0,1},
      {1,1},
      {2,1},
      {2,0}
    },

    // Rotation 2
    {
      {0,0},
      {1,0},
      {1,1},
      {1,2}
    },

    // Rotation 3
    {
      {0,1},
      {0,2},
      {1,1},
      {2,1}
    }
  }
};


// =====================================================
// CHECK IF PIECE CAN MOVE
// =====================================================

bool canMove(int newX, int newY, int newRotation) {

  for (int i = 0; i < 4; i++) {

    int x = newX + pieces[pieceType][newRotation][i][0];
    int y = newY + pieces[pieceType][newRotation][i][1];

    // Outside screen
    if (x < 0 || x >= 8 || y < 0 || y >= 8) {
      return false;
    }

    // Hit another block
    if (board[y] & (1 << x)) {
      return false;
    }
  }

  return true;
}


// =====================================================
// DRAW EVERYTHING
// =====================================================
void drawGame() {

  matrix.clearDisplay(0);

  // Draw locked blocks
  for (int y = 0; y < 8; y++) {
    for (int x = 0; x < 8; x++) {

      if (board[y] & (1 << x)) {
        matrix.setLed(0, x, 7 - y, true);
      }
    }
  }

  // Draw falling piece
  for (int i = 0; i < 4; i++) {

    int x = pieceX + pieces[pieceType][rotation][i][0];
    int y = pieceY + pieces[pieceType][rotation][i][1];

    if (x >= 0 && x < 8 && y >= 0 && y < 8) {
      matrix.setLed(0, x, 7 - y, true);
    }
  }
}

// =====================================================
// LOCK PIECE
// =====================================================

void lockPiece() {

  for (int i = 0; i < 4; i++) {

    int x = pieceX + pieces[pieceType][rotation][i][0];
    int y = pieceY + pieces[pieceType][rotation][i][1];

    board[y] |= (1 << x);
  }

  clearLines();

  spawnPiece();
}


// =====================================================
// CLEAR FULL LINES
// =====================================================

void clearLines() {

  for (int y = 7; y >= 0; y--) {

    if (board[y] == 0xFF) {

      // Move everything down
      for (int row = y; row > 0; row--) {

        board[row] = board[row - 1];

      }

      board[0] = 0;

      // Check same row again
      y++;
    }
  }
}


// =====================================================
// CREATE NEW RANDOM PIECE
// =====================================================

void spawnPiece() {

  pieceType = random(0, 3);

  rotation = 0;

  pieceX = 2;
  pieceY = 0;

  // Can't spawn = game over
  if (!canMove(pieceX, pieceY, rotation)) {

    gameOver();

  }
}


// =====================================================
// GAME OVER
// =====================================================

void gameOver() {

  // Flash screen
  for (int flash = 0; flash < 3; flash++) {

    for (int row = 0; row < 8; row++) {

      matrix.setRow(0, row, 0xFF);

    }

    delay(250);

    matrix.clearDisplay(0);

    delay(250);
  }


  // Clear board
  for (int i = 0; i < 8; i++) {

    board[i] = 0;

  }

  pieceType = random(0, 3);
  rotation = 0;
  pieceX = 2;
  pieceY = 0;
}


// =====================================================
// SETUP
// =====================================================

void setup() {

  pinMode(JOY_SW, INPUT_PULLUP);

  matrix.shutdown(0, false);
  matrix.setIntensity(0, 5);
  matrix.clearDisplay(0);

  // Random pieces
  randomSeed(analogRead(A3));

  spawnPiece();
}


// =====================================================
// LOOP
// =====================================================

void loop() {

  int joyX = analogRead(JOY_X);
  int joyY = analogRead(JOY_Y);

  bool buttonPressed = digitalRead(JOY_SW) == LOW;


  // ---------------- LEFT ----------------

  if (joyX < 300 && millis() - lastMove > 150) {

    if (canMove(pieceX - 1, pieceY, rotation)) {

      pieceX--;

    }

    lastMove = millis();
  }


  // ---------------- RIGHT ----------------

  if (joyX > 700 && millis() - lastMove > 150) {

    if (canMove(pieceX + 1, pieceY, rotation)) {

      pieceX++;

    }

    lastMove = millis();
  }


  // ---------------- ROTATE ----------------

  if (buttonPressed &&
      !lastButton &&
      millis() - lastRotate > 150) {

    int newRotation = (rotation + 1) % 4;

    if (canMove(pieceX, pieceY, newRotation)) {

      rotation = newRotation;

    }

    lastRotate = millis();
  }

  lastButton = buttonPressed;


  // ---------------- FAST DROP ----------------

  int currentFallSpeed = fallSpeed;

  if (joyY > 700) {

    currentFallSpeed = 80;

  }


  // ---------------- FALL ----------------

  if (millis() - lastFall > currentFallSpeed) {

    if (canMove(pieceX, pieceY + 1, rotation)) {

      pieceY++;

    }

    else {

      lockPiece();

    }

    lastFall = millis();
  }


  drawGame();
}