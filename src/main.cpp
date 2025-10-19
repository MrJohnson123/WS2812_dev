#include <Adafruit_NeoMatrix.h>
#include <Adafruit_GFX.h>

#define LED_PIN     37   // 控制引脚 GPIO37
#define MATRIX_WIDTH 32  // 灯板宽度
#define MATRIX_HEIGHT 8  // 灯板高度

// 初始化 LED 矩阵
Adafruit_NeoMatrix matrix = Adafruit_NeoMatrix(
  MATRIX_WIDTH, MATRIX_HEIGHT, LED_PIN,
  NEO_MATRIX_TOP +      // 每列从上到下
  NEO_MATRIX_LEFT +     // 列从左到右
  NEO_MATRIX_COLUMNS +  // 列优先排列
  NEO_MATRIX_PROGRESSIVE, // 无Zigzag（连续排列）
  NEO_GRB + NEO_KHZ800
);

// 动画模式枚举
enum AnimationMode {
  MODE_FIRE,
  MODE_PLASMA,
  MODE_GAME_OF_LIFE,
  MODE_TEXT_SCROLL,
  MODE_SPECTRUM_ANALYZER,
  MODE_CLOCK,
  MODE_SNAKE_GAME
};

AnimationMode currentMode = MODE_FIRE;
unsigned long lastModeChange = 0;
const unsigned long MODE_DURATION = 10000; // 每个模式显示10秒

// 游戏状态变量
bool gameOfLifeGrid[32][8] = {0};
bool newGameOfLifeGrid[32][8] = {0};
int snakeX[64], snakeY[64];
int snakeLength = 3;
int foodX, foodY;
int dirX = 1, dirY = 0;

// 频谱分析模拟数据
float spectrumData[32] = {0};

// 彩虹色轮生成函数
uint32_t Wheel(byte WheelPos) {
  if(WheelPos < 85) {
    return matrix.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
  } else if(WheelPos < 170) {
    WheelPos -= 85;
    return matrix.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  } else {
    WheelPos -= 170;
    return matrix.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
}

// 火焰效果
void fireEffect() {
  static uint8_t heat[MATRIX_WIDTH][MATRIX_HEIGHT];
  
  // 在底部随机生成热源
  for(int x = 0; x < MATRIX_WIDTH; x++) {
    heat[x][MATRIX_HEIGHT-1] = random(150, 255);
  }
  
  // 热量向上传播
  for(int y = 0; y < MATRIX_HEIGHT-1; y++) {
    for(int x = 0; x < MATRIX_WIDTH; x++) {
      // 热量向上扩散并衰减
      int dissipation = random(0, 30);
      int newHeat = (heat[x][y+1] + heat[(x+1)%MATRIX_WIDTH][y+1] + heat[(x-1+MATRIX_WIDTH)%MATRIX_WIDTH][y+1]) / 3;
      heat[x][y] = max(0, newHeat - dissipation);
    }
  }
  
  // 根据热量值设置颜色
  for(int y = 0; y < MATRIX_HEIGHT; y++) {
    for(int x = 0; x < MATRIX_WIDTH; x++) {
      byte heatValue = heat[x][y];
      if(heatValue < 85) {
        matrix.drawPixel(x, y, matrix.Color(heatValue * 3, 0, 0));
      } else if(heatValue < 170) {
        matrix.drawPixel(x, y, matrix.Color(255, (heatValue-85) * 3, 0));
      } else {
        matrix.drawPixel(x, y, matrix.Color(255, 255, (heatValue-170) * 3));
      }
    }
  }
}

// 等离子效果
void plasmaEffect() {
  static long counter = 0;
  counter += 2;
  
  for(int x = 0; x < MATRIX_WIDTH; x++) {
    for(int y = 0; y < MATRIX_HEIGHT; y++) {
      // 多个正弦波叠加产生等离子效果
      int color = (sin(x * 0.3 + counter * 0.02) + 
                  sin(y * 0.3 + counter * 0.03) + 
                  sin((x + y) * 0.2 + counter * 0.04) + 
                  sin(sqrt(x*x + y*y) * 0.1 + counter * 0.05)) * 32 + 128;
      
      matrix.drawPixel(x, y, Wheel(color & 255));
    }
  }
}

// 初始化生命游戏
void initGameOfLife() {
  for(int x = 0; x < MATRIX_WIDTH; x++) {
    for(int y = 0; y < MATRIX_HEIGHT; y++) {
      gameOfLifeGrid[x][y] = (random(100) < 30); // 30%的细胞存活
    }
  }
}

// 生命游戏迭代
void gameOfLife() {
  // 计算下一代
  for(int x = 0; x < MATRIX_WIDTH; x++) {
    for(int y = 0; y < MATRIX_HEIGHT; y++) {
      int neighbors = 0;
      
      // 计算周围存活细胞数量
      for(int dx = -1; dx <= 1; dx++) {
        for(int dy = -1; dy <= 1; dy++) {
          if(dx == 0 && dy == 0) continue;
          int nx = (x + dx + MATRIX_WIDTH) % MATRIX_WIDTH;
          int ny = (y + dy + MATRIX_HEIGHT) % MATRIX_HEIGHT;
          if(gameOfLifeGrid[nx][ny]) neighbors++;
        }
      }
      
      // 应用生命游戏规则
      if(gameOfLifeGrid[x][y]) {
        newGameOfLifeGrid[x][y] = (neighbors == 2 || neighbors == 3);
      } else {
        newGameOfLifeGrid[x][y] = (neighbors == 3);
      }
    }
  }
  
  // 更新显示
  for(int x = 0; x < MATRIX_WIDTH; x++) {
    for(int y = 0; y < MATRIX_HEIGHT; y++) {
      gameOfLifeGrid[x][y] = newGameOfLifeGrid[x][y];
      if(gameOfLifeGrid[x][y]) {
        matrix.drawPixel(x, y, matrix.Color(0, 255, 0));
      } else {
        matrix.drawPixel(x, y, matrix.Color(0, 0, 0));
      }
    }
  }
}

// 文字滚动效果
void textScrollEffect() {
  static int xPos = MATRIX_WIDTH;
  static const char* texts[] = {"ESP32-S3", "WS2812B", "32x8 MATRIX", "HELLO!"};
  static int textIndex = 0;
  
  matrix.fillScreen(0);
  matrix.setTextColor(matrix.Color(0, 255, 255));
  matrix.setCursor(xPos, 1);
  matrix.print(texts[textIndex]);
  
  xPos--;
  int textWidth = strlen(texts[textIndex]) * 6;
  if(xPos < -textWidth) {
    xPos = MATRIX_WIDTH;
    textIndex = (textIndex + 1) % 4;
  }
}

// 模拟频谱分析仪
void spectrumAnalyzer() {
  // 模拟频谱数据（正弦波）
  static float time = 0;
  time += 0.1;
  
  for(int i = 0; i < 32; i++) {
    spectrumData[i] = (sin(time + i * 0.2) + 1) * 3.5;
  }
  
  // 绘制频谱柱
  for(int x = 0; x < MATRIX_WIDTH; x++) {
    int height = min(MATRIX_HEIGHT, (int)spectrumData[x]);
    for(int y = 0; y < MATRIX_HEIGHT; y++) {
      if(y < height) {
        int colorValue = map(y, 0, MATRIX_HEIGHT-1, 0, 255);
        matrix.drawPixel(x, MATRIX_HEIGHT-1-y, Wheel(colorValue));
      } else {
        matrix.drawPixel(x, MATRIX_HEIGHT-1-y, 0);
      }
    }
  }
}
void spawnFood() {
  bool validPosition = false;
  while(!validPosition) {
    foodX = random(0, MATRIX_WIDTH);
    foodY = random(0, MATRIX_HEIGHT);
    validPosition = true;
    for(int i = 0; i < snakeLength; i++) {
      if(snakeX[i] == foodX && snakeY[i] == foodY) {
        validPosition = false;
        break;
      }
    }
  }
}

// 贪吃蛇游戏
void initSnakeGame() {
  snakeLength = 3;
  for(int i = 0; i < snakeLength; i++) {
    snakeX[i] = 5 - i;
    snakeY[i] = 4;
  }
  dirX = 1; dirY = 0;
  spawnFood();
}


void snakeGame() {
  static unsigned long lastMove = 0;
  if(millis() - lastMove < 200) return; // 控制蛇的移动速度
  lastMove = millis();
  
  // 移动蛇身
  for(int i = snakeLength-1; i > 0; i--) {
    snakeX[i] = snakeX[i-1];
    snakeY[i] = snakeY[i-1];
  }
  snakeX[0] = (snakeX[0] + dirX + MATRIX_WIDTH) % MATRIX_WIDTH;
  snakeY[0] = (snakeY[0] + dirY + MATRIX_HEIGHT) % MATRIX_HEIGHT;
  
  // 检查是否吃到食物
  if(snakeX[0] == foodX && snakeY[0] == foodY) {
    snakeLength = min(snakeLength + 1, 64);
    spawnFood();
  }
  
  // 绘制
  matrix.fillScreen(0);
  // 绘制食物
  matrix.drawPixel(foodX, foodY, matrix.Color(255, 0, 0));
  // 绘制蛇身
  for(int i = 0; i < snakeLength; i++) {
    int brightness = map(i, 0, snakeLength-1, 100, 255);
    matrix.drawPixel(snakeX[i], snakeY[i], matrix.Color(0, brightness, 0));
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Starting Enhanced LED Matrix Demo...");

  matrix.begin();
  matrix.setBrightness(10);
  matrix.setTextWrap(false);
  matrix.setTextSize(1);
  
  // 初始化各种效果
  initGameOfLife();
  initSnakeGame();
  
  Serial.println("Demo started! Modes will cycle every 10 seconds.");
}

void loop() {
  matrix.fillScreen(0);
  
  // 每10秒切换一个模式
  if(millis() - lastModeChange > MODE_DURATION) {
    currentMode = (AnimationMode)((currentMode + 1) % 7);
    lastModeChange = millis();
    Serial.print("Switching to mode: ");
    Serial.println(currentMode);
  }
  
  // 根据当前模式执行相应的动画
  switch(currentMode) {
    case MODE_FIRE:
      fireEffect();
      break;
    case MODE_PLASMA:
      plasmaEffect();
      break;
    case MODE_GAME_OF_LIFE:
      gameOfLife();
      break;
    case MODE_TEXT_SCROLL:
      textScrollEffect();
      break;
    case MODE_SPECTRUM_ANALYZER:
      spectrumAnalyzer();
      break;
    case MODE_SNAKE_GAME:
      snakeGame();
      break;
  }
  
  matrix.show();
  delay(50);
}