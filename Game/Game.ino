#include <LiquidCrystal.h>

const int REGISTER_SELECT_PIN = 12;
const int READ_WRITE_PIN = 10;
const int ENABLE_PIN = 11;

const int DPAD_PIN_UP = 9;
const int DPAD_PIN_DOWN = 8;
const int DPAD_PIN_RIGHT = 7;
const int DPAD_PIN_LEFT = 6;

const int DATA_PIN_4 = 5;
const int DATA_PIN_5 = 4;
const int DATA_PIN_6 = 3;
const int DATA_PIN_7 = 2;


const int FRAMES_PER_SECOND = 60;
const long FRAME_TIME_MICROSECONDS = 1000000 / FRAMES_PER_SECOND;

LiquidCrystal lcd(REGISTER_SELECT_PIN, READ_WRITE_PIN, ENABLE_PIN, DATA_PIN_4, DATA_PIN_5, DATA_PIN_6, DATA_PIN_7);

const uint8_t NUM_SECTIONS = 2;

char overworldContents[NUM_SECTIONS][2][16] = {
  {
    "  \0 [1]     {3} ",
    "        (2)     ",
  },
  {
    "     \1775\176     \3777\377",
    " :4:     <6>    ",
  },
};

int8_t last_input_x = 0;

struct Block {
  bool exists;
  uint8_t parts[4];
};

struct BlockCatchGame {
  uint8_t position;
  uint8_t block_spawn_timer;
  uint8_t block_spawn_delay;
  uint8_t block_motion_timer;
  uint8_t block_motion_delay;
  uint8_t difficulty_timer;
  bool game_over;
  Block blocks[8];
  Block next_block;
};

void updateBlockCatchGame(BlockCatchGame& game, int8_t input_x, int8_t input_y);
BlockCatchGame newBlockCatchGame();
void resetBlockCatchGame();

BlockCatchGame block_catch_game = newBlockCatchGame();

uint8_t game_mode = 0;

struct OverworldController {
  uint8_t position;
  uint8_t section;
};

// WTF: For some fucking reason putting any functions definition above
// updateOverworld causes an error inside of it.

void updateOverworld(OverworldController& overworld, int8_t input_x, int8_t input_y) {
  uint8_t old_position = overworld.position;
  uint8_t old_section = overworld.section;

  if (input_y > 0) {
    overworld.position |= 1;
  } else if (input_y < 0) {
    overworld.position &= ~1;
  }

  if (input_x != last_input_x) {
    if (input_x > 0) {
      if (overworld.position < 30) {
        overworld.position += 2;
      } else if (overworld.section < NUM_SECTIONS - 1) {
        overworld.position -= 30;
        overworld.section += 1;
      }
    } else if (input_x < 0) {
      if (overworld.position > 1) {
        overworld.position -= 2;
      } else if (overworld.section > 0) {
        overworld.position += 30;
        overworld.section -= 1;
      }
    }

    last_input_x = input_x;
  }

  if (overworld.section != old_section) {
    printOverworld(overworld.section);
  } else if (overworld.position != old_position) {
    uint8_t new_x = overworld.position >> 1;
    uint8_t new_y = overworld.position & 1;

    char target_tile = overworldContents[overworld.section][new_y][new_x];

    if (target_tile == ' ') {
      uint8_t x = old_position >> 1;
      uint8_t y = old_position & 1;
      lcd.setCursor(x, y);
      lcd.write(overworldContents[overworld.section][y][x]);
    } else {
      overworld.position = old_position;

      switch (target_tile) {
        case '1':
          game_mode = 1;
          block_catch_game = newBlockCatchGame();
          resetBlockCatchGame();
          break;
      }
    }
  }

  if (overworld.position != old_position) {
    lcd.setCursor(overworld.position >> 1, overworld.position & 1);
    lcd.write(byte(0));
  }
}

void printOverworld(uint8_t section) {
  for (uint8_t y = 0; y < 2; y += 1) {
    lcd.setCursor(0, y);

    for (uint8_t x = 0; x < 16; x += 1) {
      lcd.write(overworldContents[section][y][x]);
    }
  }
}

OverworldController overworld = OverworldController {
  .position = 0,
  .section = 0,
};

void loadOverworld() {
  game_mode = 0;

  printOverworld(overworld.section);

  lcd.setCursor(overworld.position >> 1, overworld.position & 1);
  lcd.write(byte(0));
}


Block newBlock(uint8_t num_x, uint8_t num_o) {
  uint8_t parts[4] = {};
  uint8_t i = 0;

  if (num_x + num_o <= 4) {
    while (i < num_x) {
      parts[i] = 1;
      i += 1;
    }

    while (i < num_x + num_o) {
      parts[i] = 2;
      i += 1;
    }
  }

  while (i < 4) {
    parts[i] = 0;
    i += 1;
  }

  Block new_block = Block {
    .exists = true,
    .parts = {},
  };

  for (uint8_t j = 0; j < 4; j += 1) {
    uint8_t next_index = random(i);
    i -= 1;
    new_block.parts[j] = parts[next_index];
    parts[next_index] = parts[i];
  }

  return new_block;
}

void drawBlockAt(Block& block, uint8_t position) {
  if (!block.exists) {
    return;
  }

  for (uint8_t x = 0; x < 2; x += 1) {
    for (uint8_t y = 0; y < 2; y += 1) {
      lcd.setCursor(position * 2 + x, y);
      uint8_t index = y + 2 * x;

      switch (block.parts[index]) {
        case 0:
          if (position > 0) {
            lcd.write('_');
          }
          break;
        case 1:
          lcd.write('\377');
          break;
        case 2:
          lcd.write(byte(1));
          break;
      }
    }
  }
}

void clearBlockAt(Block& block, uint8_t position) {
  if (!block.exists) {
    return;
  }

  for (uint8_t x = 0; x < 2; x += 1) {
    for (uint8_t y = 0; y < 2; y += 1) {
      lcd.setCursor(position * 2 + x, y);
      uint8_t index = y + 2 * x;

      if (position > 0 || block_catch_game.position != index) {
        lcd.write(' ');
      }
    }
  }
}

void updateBlockCatchGame(BlockCatchGame& game, int8_t input_x, int8_t input_y) {
  uint8_t old_position = game.position;

  if (!game.game_over) {
    if (input_y > 0) {
      game.position |= 1;
    } else if (input_y < 0) {
      game.position &= ~1;
    }

    if (input_x > 0) {
      game.position |= 2;
    } else if (input_x < 0) {
      game.position &= ~2;
    }

    if (game.position != old_position) {
      uint8_t new_tile = 0;

      if (game.blocks[0].exists) {
        new_tile = game.blocks[0].parts[game.position];
      }

      if (new_tile == 1) {
        game.position = old_position;
      } else {
        lcd.setCursor(old_position >> 1, old_position & 1);
        if (game.next_block.exists && game.next_block.parts[old_position] != 1) {
          lcd.write('_');
        } else {
          lcd.write(' ');
        }
      }
    }

    if (game.position != old_position) {
      lcd.setCursor(game.position >> 1, game.position & 1);
      lcd.write(byte(0));
      game.blocks[0].parts[game.position] = 0;
    }
  }

  if (game.block_motion_timer > 0) {
    game.block_motion_timer -= 1;
  } else if (game.game_over) {
    loadOverworld();
  } else {
    if (game.difficulty_timer > 0) {
      game.difficulty_timer -= 1;
    } else {
      game.difficulty_timer = 30;
      
      if (game.block_spawn_delay > 1) {
        game.block_spawn_delay -= 1;
      }
    }

    game.block_motion_timer = game.block_motion_delay;

    for (uint8_t x = 0; x < 8; x += 1) {
      clearBlockAt(game.blocks[x], x);
    }

    for (uint8_t i = 0; i < 7; i += 1) {
      game.blocks[i] = game.blocks[i + 1];
    }

    if (game.block_spawn_timer > 0) {
      game.block_spawn_timer -= 1;
      game.blocks[7].exists = false;
    } else {
      game.block_spawn_timer = game.block_spawn_delay;
      bool add_o = random(4) == 0;
      game.blocks[7] = newBlock(random(!add_o, 4), add_o);
    }

    if (game.blocks[0].exists) {
      game.next_block.exists = false;

      if (game.blocks[0].parts[game.position] == 1) {
        game.game_over = true;
        game.block_motion_timer = 150;
      } else {
        game.blocks[0].parts[game.position] = 0;
      }
    } else {
      for (uint8_t i = 1; i < 8; i += 1) {
        if (game.blocks[i].exists) {
          game.next_block = game.blocks[i];

          for (uint8_t x = 0; x < 2; x += 1) {
            for (uint8_t y = 0; y < 2; y += 1) {
              lcd.setCursor(x, y);
              uint8_t index = y + 2 * x;

              if (index == game.position) {
                continue;
              }

              if (game.next_block.parts[index] != 1) {
                lcd.write('_');
              }
            }
          }

          break;
        }
      }
    }

    for (uint8_t x = 0; x < 8; x += 1) {
      drawBlockAt(game.blocks[x], x);
    }
  }
}

BlockCatchGame newBlockCatchGame() {
  BlockCatchGame game = BlockCatchGame {
    .position = 0,
    .block_spawn_timer = 0,
    .block_spawn_delay = 4,
    .block_motion_timer = 0,
    .block_motion_delay = 30,
    .difficulty_timer = 30,
    .game_over = false,
    .blocks = {},
    .next_block = Block { .exists = false },
  };

  return game;
}

void resetBlockCatchGame() {
  lcd.clear();
  lcd.write(byte(0));
}

const uint8_t NUM_SPECIAL_CHARACTERS = 7;
const uint8_t SPECIAL_CHARACTERS[NUM_SPECIAL_CHARACTERS][8] = {
  // Player
  {
    B00100,
    B01010,
    B00000,
    B11011,
    B10001,
    B10101,
    B01010,
    B01010,
  },
  // Diamond
  {
    B00000,
    B00000,
    B00100,
    B01110,
    B11111,
    B01110,
    B00100,
    B00000,
  },
  // Heart
  {
    B00000,
    B00000,
    B01010,
    B11111,
    B11111,
    B01110,
    B00100,
    B00000,
  },
  // Spade
  {
    B00000,
    B00100,
    B01110,
    B11111,
    B11111,
    B00100,
    B01110,
    B00000,
  },
  // Club
  {
    B00000,
    B01110,
    B01110,
    B10101,
    B11111,
    B00100,
    B01110,
    B00000,
  },
  // Top
  {
    B11111,
    B11111,
    B11111,
    B11111,
    B00000,
    B00000,
    B00000,
    B00000,
  },
  // Bottom
  {
    B00000,
    B00000,
    B00000,
    B00000,
    B11111,
    B11111,
    B11111,
    B11111,
  },
};

void setup() {
  for (uint8_t i = 0; i < NUM_SPECIAL_CHARACTERS; i += 1) {
    lcd.createChar(i, SPECIAL_CHARACTERS[i]);
  }

  lcd.begin(16, 2, LCD_5x8DOTS);

  pinMode(DPAD_PIN_UP, INPUT_PULLUP);
  pinMode(DPAD_PIN_DOWN, INPUT_PULLUP);
  pinMode(DPAD_PIN_RIGHT, INPUT_PULLUP);
  pinMode(DPAD_PIN_LEFT, INPUT_PULLUP);

  loadOverworld();

  // Keep the randomness from being exactly the same every time
  randomSeed(analogRead(0) << 2);
}

void loop() {
  long start_time_microseconds = micros();

  // Keep the randomness from being exactly the same every time
  random(start_time_microseconds);

  int8_t input_x = 0;
  int8_t input_y = 0;

  input_x += !digitalRead(DPAD_PIN_RIGHT);
  input_x -= !digitalRead(DPAD_PIN_LEFT);

  input_y += !digitalRead(DPAD_PIN_DOWN);
  input_y -= !digitalRead(DPAD_PIN_UP);

  switch (game_mode) {
    case 0: 
      updateOverworld(overworld, input_x, input_y);
      break;
    case 1: 
      updateBlockCatchGame(block_catch_game, input_x, input_y);
      break;
  }

  unsigned long frameTime = micros() - start_time_microseconds;

  if (frameTime < FRAME_TIME_MICROSECONDS) {
    unsigned long time = FRAME_TIME_MICROSECONDS - frameTime;
    delayMicroseconds(time % 1000);
    delay(time / 1000);
  }
}
