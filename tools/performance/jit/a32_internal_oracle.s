.syntax unified
.arm
.text
.global tfx_oracle2
tfx_oracle2:
 mov r3,r1
 movw r2,#1022
 ldrh r1,[r3,r2]
 strh r1,[r3,r2]
 ldrh r1,[r2]
 sxtb r1,r1
 sxth r1,r1
 asr r1,r1,#15
 bx lr
