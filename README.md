ระบบขับเคลื่อนเพนดูลัมแบบปรับความถี่ได้ โมดูลรักษาจังหวะเพนดูลัมไร้หยุด จำลองการเคลื่อนที่ต่อเนื่องไม่รู้จบ

Perpetual-Motion Simulation Drive • Tunable Harmonic Pendulum Drive

ESP32_Perpetual_Motion_Harmonic_Pendulum_Drive_V2.3.4   =   23-12-2569

โค้ดด้านล่างนี้รวมทั้ง 2 โหมดการทำงาน ไว้ในตัวเดียวสำหรับ ESP32 พร้อมหน้า Web UI ควบคุมแบบเรียลไทม์ เพื่อให้ปรับจูนความถี่ แรงผลัก และจังหวะเฟสได้ทันทีผ่านมือถือ หรือคอมพิวเตอร์

<img width="1152" height="864" alt="image_c05eba93" src="https://github.com/user-attachments/assets/ae48404e-6668-48b2-95f2-5aade47d8762" />

1. การต่อวงจร (Pinout)

• Hall Effect Sensor (เช่น A3144): ต่อเข้าขา GPIO 27 (ตั้งค่า INPUT_PULLUP ไว้ในโค้ดแล้ว หากใช้แบบโมดูล 3 ขา ต่อ VCC 3.3V, GND, OUT -> GPIO 27)
• Drive Coil (ผ่าน MOSFET เช่น IRLZ44N / AOD4184): ต่อขา Gate เข้า GPIO 26 (ควรมีตัวต้านทาน 100Ω อนุกรมที่ขา Gate, 10kΩ Pull-down ลง GND และไดโอด 1N4007 คร่อมขดลวดป้องกันไฟย้อนกลับ)

<img width="1152" height="864" alt="image_1ae347ae" src="https://github.com/user-attachments/assets/c5d32303-7818-4d86-b9f6-abef67f786b8" />

2. โค้ด Arduino C++ สำหรับ ESP32

#include <WiFi.h>
#include <WebServer.h>

// ================= ตั้งค่า WiFi =================

const char* ssid = "Pendulum_Drive_AP"; // ชื่อ WiFi ที่ ESP32 ปล่อยออกมา

const char* password = "";              // เว้นว่างไว้เพื่อให้เชื่อมต่อได้ทันที


3. วิธีใช้งานและจุดเด่นของโค้ด

1. เชื่อมต่อหน้าควบคุม: อัปโหลดโค้ดลง ESP32 แล้วนำมือถือ/คอมพิวเตอร์เชื่อมต่อ WiFi ชื่อ Pendulum_Drive_AP จากนั้นเปิดเบราว์เซอร์ไปที่ 192.168.4.1
2. โหมด 1 (Perpetual Auto): ทำงานแบบ Closed-Loop รอรับสัญญาณจาก Hall Sensor หน่วงเวลาตามค่า Phase Delay เพื่อให้ลูกตุ้มผ่านจุดกึ่งกลางไปเล็กน้อย แล้วจึงปล่อยพัลส์ผลักส่ง ทำให้แกว่งต่อเนื่องไม่หยุด
3. โหมด 2 (Harmonic Freq): ทำงานแบบ Open-Loop ปรับความถี่ได้ตั้งแต่ 0.20 Hz – 5.00 Hz ใช้ทดลองหาจุดสั่นพ้อง (Resonance) หรือทดลองสร้างการแกว่งแบบ อลวน (Chaos)

4. ร่วมกับแม่เหล็กถาวรที่ฐาน
5. ความถี่ PWM 20kHz: ใช้ความถี่สูงในการควบคุมกำลังไฟ (Kick Power) ทำให้ขดลวดไม่เกิดเสียงจี่/เสียงหวีดรบกวนขณะทำงาน

• เพิ่มโหมดพิเศษ: เช่น โหมดสลับขั้วดูด-ผลัก (ใช้ H-Bridge L298N / DRV8833) หรือโหมดสุ่มจังหวะผลักเพื่อกระตุ้นความ อลวน (Chaos Mode) การทำให้ลูกตุ้มหลุดจากการแกว่งเป็นจังหวะสม่ำเสมอ (Periodic) ไปสู่การแกว่งที่ คาดเดาทิศทางและจังหวะไม่ได้ (Chaotic) แต่ยังคงแกว่งต่อเนื่องไม่หยุด อลวน สะเปะสะปะ มั่ว และสุ่ม

• การแสดงผลบนตัวเครื่อง: เพิ่มโค้ดแสดงค่าความถี่และสถานะบนจอ OLED (I2C) หรือเพิ่มปุ่มกด/ตัวต้านทานปรับค่าได้ (Potentiometer) โดยไม่ต้องใช้ WiFi

https://quad3d-tin.lnwshop.com/contactus

เบอร์โทร	0860540582
อีเมล	tinnakon_za@hotmail.com
facebook.com/tinnakonza
youtube.com/user/tinnakon6094
<img width="220" height="220" alt="6a" src="https://github.com/user-attachments/assets/8800f3cd-5a2c-4a91-a1cc-03c5dfed42e1" />
