#有藍芽有CAM - 最終辨識

import cv2
import numpy as np
import serial
import time
import copy
import math
import webbrowser #開網頁



camera = cv2.VideoCapture(0)
camera.set(50,100)
cam = cv2.VideoCapture('http://192.168.137.180:81/stream')
cap_region_x_begin=0.6  # start point/total width
cap_region_y_end=0.4  # start point/total width
qx_list = []
qy_list = []

ret, img = cam.read()
avg = cv2.blur(img, (4, 4))
avg_float = np.float32(avg)
area = img.shape[1]*img.shape[0]

C = False
condition = True
s = False
w = True
firstFrame = None
triggerSwitch = False 

img_mean = 0
drawing = 0 
st_time = 0
flg=0
q = 0
num_frames = 0

# 使用COM接藍牙
COM_PORT = 'COM5'
COM_PORT2 = 'COM13'
BAUD_RATES = 115200
ser = serial.Serial(COM_PORT, BAUD_RATES)
ser2 = serial.Serial(COM_PORT2, BAUD_RATES)


def calculateFingers(res,drawing):  # -> finished bool, cnt: finger count
    #  convexity defect
    
    hull = cv2.convexHull(res, returnPoints=False)
    if len(hull) > 3:
        defects = cv2.convexityDefects(res, hull)
        if type(defects) != type(None):  # avoid crashing.   (BUG not found)

            cnt = 0
            for i in range(defects.shape[0]):  # calculate the angle
                s, e, f, d = defects[i][0]
                start = tuple(res[s][0])
                end = tuple(res[e][0])
                far = tuple(res[f][0])
                a = math.sqrt((end[0] - start[0]) ** 2 + (end[1] - start[1]) ** 2)
                b = math.sqrt((far[0] - start[0]) ** 2 + (far[1] - start[1]) ** 2)
                c = math.sqrt((end[0] - far[0]) ** 2 + (end[1] - far[1]) ** 2)
                angle = math.acos((b ** 2 + c ** 2 - a ** 2) / (2 * b * c))  # cosine theorem
                if angle <= math.pi / 2:  # angle less than 90 degree, treat as fingers
                    cnt += 1
                    cv2.circle(drawing, far, 8, [211, 84, 0], -1)
            return True, cnt
    return False, 0 

def img_process(frame):
  frame = cv2.flip(frame,1)
  cv2.rectangle(frame, (int(cap_region_x_begin * frame.shape[1]), 0),
           (frame.shape[1], int(cap_region_y_end * frame.shape[0])), (255, 0, 0), 2)
  frame2 = frame[0:int(cap_region_y_end * frame.shape[0]),
            int(cap_region_x_begin * frame.shape[1]):frame.shape[1]]  # clip the ROI
  gray = cv2.cvtColor(frame2, cv2.COLOR_BGR2GRAY)
  gray = cv2.medianBlur(gray, 3)
  
  return gray, frame

def img_ads(gray):
  frameDelta = cv2.absdiff(firstFrame, gray)
  #cv2.imshow("Delta_Check",frameDelta)
  #cv2.imshow("gray_Check",gray)
  thresh = cv2.threshold(frameDelta,50, 255, cv2.THRESH_BINARY)[1] #diff 之後的影象進行二值化
  #cv2.imshow('thresh', thresh)
  thresh = cv2.dilate(thresh, None, iterations=3)
  thresh = cv2.erode(thresh, None, iterations=2)
  cv2.imshow('Final', thresh)
  pic_nums = np.array(thresh)
  img_mean = pic_nums.mean()
  p0 = cv2.goodFeaturesToTrack(thresh, 500, 0.01, 10) #識別角點
  return p0, thresh, img_mean

def motion_calculate(p0, frame): 
    x_sum = 0
    y_sum = 0
   
    for i,old in enumerate(p0):
      x, y = old.ravel()
      x_sum += x
      y_sum += y
    x_avg = x_sum / len(p0)
    y_avg = y_sum / len(p0)
    cv2.putText(frame, "X : " + str(x_avg), (320,270), 0, 0.7, (0,201,87),2)
    cv2.putText(frame, "Y : " + str(y_avg), (320,310), 0, 0.7, (106,90,205),2)
    frame = cv2.circle(frame,(int((frame.shape[1]*0.6)+x_avg),int(y_avg)),5,(250,0,0),-1)
    return x_avg, y_avg, frame

def motion_result(qx_list, qy_list, C):
    #判斷是否獲得足夠樣本
    if len(qx_list) >= 3 or len(qy_list) >= 3: 

         diff_x = qx_list[-1] - qx_list[0] #最後一個元素減去第一個元素
         diff_y = qy_list[-1] - qy_list[0]
         
         #print(len(qx_list), len(qy_list)) #Check the num
         #print("diff_x is %.3f ； diff_y is %.3f " %(diff_x ,diff_y)) #Check the diff

         if abs(diff_x) > abs(diff_y) and abs(diff_x) > 50:  # XY判斷
            if diff_x < 0:
                print("Turn left\n")
                ser.write(b'A\n')
            elif diff_x > 0:
                print("Turn right\n")
                ser.write(b'D\n')
            C = False
         elif abs(diff_x) < abs(diff_y) and abs(diff_y) >= 70:
            if diff_y < 0 :
                if C is False:
                  print("Go forward\n")
                  ser.write(b'W\n')
                  C = True
                elif C is True:
                  print("Climb！")
                  ser.write(b'B\n')
                  C = False
            elif diff_y > 0:
                print("Go backward\n")
                ser.write(b'S\n')
                C = False
    qy_list.clear()
    qx_list.clear()
    return C

def imimg_process(avg, img):
    blur = cv2.blur(img, (4, 4))
    diff = cv2.absdiff(avg, blur)
    gray = cv2.cvtColor(diff, cv2.COLOR_BGR2GRAY)
    ret, thresh = cv2.threshold(gray, 50, 255, cv2.THRESH_BINARY)
    kernel = np.ones((3, 3), np.uint8)
    thresh = cv2.morphologyEx(thresh, cv2.MORPH_OPEN, kernel, iterations=2)
    thresh = cv2.morphologyEx(thresh, cv2.MORPH_CLOSE, kernel, iterations=2)
    cnts, _ = cv2.findContours(thresh.copy(), cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)

    for c in cnts:
        # 忽略太小的區域
        if cv2.contourArea(c) < 2500:
            continue
        (x, y, w, h) = cv2.boundingRect(c)
        cv2.rectangle(img, (x, y), (x + w, y + h), (0, 255, 0), 2)
    cv2.accumulateWeighted(blur, avg_float, 0.01)
    avg = cv2.convertScaleAbs(avg_float)
    return avg, img

while True:
  
  
  #控制影像處理
  (grabbed, frame) = camera.read()
  gray, frame = img_process(frame) 
  num_frames += 1

  # 即時影像處理
  ret, img = cam.read()
  avg, img = imimg_process(avg, img)
  cv2.imshow("qwe",img)

  #將初始畫面設為背景
  if firstFrame is None:
    firstFrame = gray
    continue

  p0, thresh, img_mean = img_ads(gray) 

  if img_mean > 250 and (len(qx_list)>200 or len(qy_list)>200) :
      qx_list.clear()
      qy_list.clear()
      firstFrame = None

  #Car_Mode
  if condition is True:

      if (img_mean > 120) or (s is True) :
            if (s is False):
                print("Stop！\n")
                #print(img_mean)
                ser.write(b'P\n')
                s = True
            t = time.time() - st_time
            if p0 is None :
                s = False
                st_time = 0
                qx_list.clear()
                qy_list.clear()
            elif t > 3 and img_mean < 100:
                print("Change to the Arm_Mode！\n")
                print(len(qy_list))
                print(len(qx_list))
                ser.write(b'M\n')
                condition = False

      if (len(qx_list)>200 or len(qy_list)>200):
          qx_list.clear()
          qy_list.clear()
          firstFrame = None


      # 偵測到移動 進行計算
      if p0 is not None: 

        #設定開始偵測的時間
        if st_time == 0 :
            st_time = time.time()

        t = time.time() - st_time  #計算停留在畫面多久

        x_avg, y_avg, frame = motion_calculate(p0, frame) # 角點計算 計算出所有角點的平均值
        qx_list.append(x_avg) 
        qy_list.append(y_avg)

      # 無偵測到移動 結算位子
      elif p0 is None : 
          st_time = 0
          C = motion_result(qx_list, qy_list, C)

  #Arm_Mode
  if condition is False:
        thresh1 = copy.deepcopy(thresh)
        contours, hierarchy = cv2.findContours(thresh1, cv2.RETR_TREE, cv2.CHAIN_APPROX_SIMPLE)
        length = len(contours)
        maxArea = -1
        if length > 0:
            for i in range(length):  # 找出最大輪廓
                temp = contours[i]
                area = cv2.contourArea(temp)
                if area > maxArea:
                    maxArea = area
                    ci = i

            res = contours[ci]
            hull = cv2.convexHull(res)
            drawing = np.zeros(thresh.shape, np.uint8)
            cv2.drawContours(drawing, [res], 0, (0, 255, 0), 2)
            cv2.drawContours(drawing, [hull], 0, (0, 0, 255), 3)

            isFinishCal,cnt = calculateFingers(res,drawing)
            if cnt > 0:
                if cnt-q != 0:
                    st_time = time.time()
                    q = cnt
                    w = True
                t = time.time() - st_time
                if t > 0.75 and w is True:
                    print(cnt+1, end='')
                    flg = 0
                    if cnt == 1:
                        print(' : Arm Down！(Z)\n')
                        ser.write(b'Z\n')
                    elif cnt == 2:
                        print(' : Arm up！(X)\n')
                        ser.write(b'X\n')
                    elif cnt == 3:
                        print(' : Grab！(G)\n')
                        ser2.write(b'G\n')
                    elif cnt == 4:
                        print(' : Unloose！(O)\n')
                        ser2.write(b'O\n')
                    w = False
            elif cnt == 0 and q != 0 and flg == 0:
                print("0 : Stop！(I)\n")
                ser.write(b'I\n')
                ｑ = 0
                flg = 1
                

            cv2.imshow('output', drawing)

        #當手離開畫面則切換模式
        if p0 is None:
            condition = True
            C = False
            print("Change to the Car_Mode！")
            ser.write(b'I\n')
            ser.write(b'N\n')
            cv2.destroyWindow('output')
        
  while(ser2.in_waiting):
        det_ = ser2.read()
        if det_ == b'R':
            print("Obstacles ahead！\n")
        elif det_ == b'T':
            print("Warning！STOP！")
  
  


  cv2.imshow('frame', frame)
  num_frames += 1

  k = cv2.waitKey(10)
  if k == 27:  # press ESC to exit
      ser.write(b'I\n')
      ser.write(b'P\n')
      camera.release()
      cv2.destroyAllWindows()
      break
  elif k == ord('c'): # press 'c' to reset BG
      firstFrame = None
  elif k == ord('p'): # press 'c' to reset BG
      ser.write(b'I\n')
      ser.write(b'P\n')