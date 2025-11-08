// ===== KHAI BÁO CÁC CHÂN ĐIỀU KHIỂN =====
#define enA 10      // Chân điều khiển tốc độ động cơ trái (ENA - L298)
#define in1 9       // Chân điều khiển chiều quay động cơ trái 1
#define in2 8       // Chân điều khiển chiều quay động cơ trái 2
#define in3 7       // Chân điều khiển chiều quay động cơ phải 1
#define in4 6       // Chân điều khiển chiều quay động cơ phải 2
#define enB 5       // Chân điều khiển tốc độ động cơ phải (ENB - L298)
#define L_S A0      // Cảm biến dò line bên trái
#define R_S A1      // Cảm biến dò line bên phải
#define echo A2     // Chân Echo của cảm biến siêu âm
#define trigger A3  // Chân Trigger của cảm biến siêu âm
#define servo A5    // Chân điều khiển servo quay đầu cảm biến siêu âm

// ===== BIẾN TOÀN CỤC =====
int Set = 15;              // Ngưỡng khoảng cách an toàn (cm)
int distance_L, distance_F, distance_R;  // Biến lưu khoảng cách trái, trước, phải

// ===== THIẾT LẬP BAN ĐẦU =====
void setup() {
  Serial.begin(9600);

  // Thiết lập các chân I/O
  pinMode(R_S, INPUT);
  pinMode(L_S, INPUT);
  pinMode(echo, INPUT);
  pinMode(trigger, OUTPUT);
  pinMode(enA, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  pinMode(enB, OUTPUT);
  pinMode(servo, OUTPUT);

  // Cài tốc độ ban đầu cho động cơ
  analogWrite(enA, 200);
  analogWrite(enB, 200);

  // Di chuyển servo từ trái sang phải để "khởi động quét"
  for (int angle = 70; angle <= 140; angle += 5) {
    servoPulse(servo, angle);
  }
  // Quay ngược về trái
  for (int angle = 140; angle >= 0; angle -= 5) {
    servoPulse(servo, angle);
  }
  // Quay lại vị trí giữa
  for (int angle = 0; angle <= 70; angle += 5) {
    servoPulse(servo, angle);
  }

  // Đo khoảng cách phía trước lúc khởi động
  distance_F = Ultrasonic_read();
  delay(500);
}

// ===== CHƯƠNG TRÌNH CHÍNH =====
void loop() {
  distance_F = Ultrasonic_read();  // Đo khoảng cách vật cản phía trước
  Serial.print("D F="); Serial.println(distance_F);

  int leftSensor = digitalRead(L_S);
  int rightSensor = digitalRead(R_S);

  // ---- 1. Gặp vật cản ----
  if (distance_F <= Set && distance_F > 0) {
    Check_side();  // Tránh vật cản
  }
  // ---- 2. Gặp ngã ba (cả hai cảm biến đều trên vạch đen) ----
  else if (leftSensor == 1 && rightSensor == 1) {
    Stop();
    delay(200);
    turnLeft();    // Rẽ trái tại ngã ba
    delay(700);    // Thời gian quay (chỉnh tùy thực tế)
    forword();
    delay(500);    // Đi thêm một đoạn để ra khỏi ngã ba
  }
  // ---- 3. Dò line bình thường ----
  else if (rightSensor == 0 && leftSensor == 0) {
    forword();  // Cả hai đều không thấy vạch => đi thẳng
  }
  // ---- 4. Lệch phải ----
  else if (rightSensor == 1 && leftSensor == 0) {
    turnRight();
  }
  // ---- 5. Lệch trái ----
  else if (rightSensor == 0 && leftSensor == 1) {
    turnLeft();
  }

  delay(10);
}

// ===== HÀM ĐIỀU KHIỂN SERVO =====
void servoPulse(int pin, int angle) {
  int pwm = (angle * 11) + 500;  // Tính độ rộng xung PWM tương ứng với góc
  digitalWrite(pin, HIGH);
  delayMicroseconds(pwm);
  digitalWrite(pin, LOW);
  delay(50);
}

// ===== HÀM ĐỌC KHOẢNG CÁCH TỪ CẢM BIẾN SIÊU ÂM =====
long Ultrasonic_read() {
  digitalWrite(trigger, LOW);
  delayMicroseconds(2);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  long time = pulseIn(echo, HIGH);
  return time / 29 / 2;  // Đổi ra cm
}

// ===== HÀM SO SÁNH KHOẢNG CÁCH 2 BÊN VÀ ĐI VÒNG QUA VẬT CẢN =====
void compareDistance() {
  if (distance_L > distance_R) {
    turnLeft();  delay(500);
    forword();   delay(600);
    turnRight(); delay(500);
    forword();   delay(600);
    turnRight(); delay(400);
  } else {
    turnRight(); delay(500);
    forword();   delay(600);
    turnLeft();  delay(500);
    forword();   delay(600);
    turnLeft();  delay(400);
  }
}

// ===== KIỂM TRA HAI BÊN KHI CÓ VẬT CẢN TRƯỚC MẶT =====
void Check_side() {
  Stop();
  delay(100);

  // Quay servo sang phải và đo khoảng cách
  for (int angle = 70; angle <= 140; angle += 5) {
    servoPulse(servo, angle);
  }
  delay(300);
  distance_R = Ultrasonic_read();
  Serial.print("D R="); Serial.println(distance_R);

  // Quay servo sang trái và đo khoảng cách
  delay(100);
  for (int angle = 140; angle >= 0; angle -= 5) {
    servoPulse(servo, angle);
  }
  delay(500);
  distance_L = Ultrasonic_read();
  Serial.print("D L="); Serial.println(distance_L);

  // Quay lại vị trí trung tâm
  delay(100);
  for (int angle = 0; angle <= 70; angle += 5) {
    servoPulse(servo, angle);
  }
  delay(300);

  // So sánh và chọn hướng đi vòng
  compareDistance();
}

// ===== HÀM ĐIỀU KHIỂN CHUYỂN ĐỘNG =====
void forword() {     // Tiến thẳng
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void backword() {    // Lùi
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void turnRight() {   // Rẽ phải
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW);
  digitalWrite(in4, HIGH);
}

void turnLeft() {    // Rẽ trái
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH);
  digitalWrite(in4, LOW);
}

void Stop() {        // Dừng lại
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  digitalWrite(in3, LOW);
  digitalWrite(in4, LOW);
}
