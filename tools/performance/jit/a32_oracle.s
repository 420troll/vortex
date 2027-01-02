.syntax unified
.arm
.text
.global tfx_oracle
tfx_oracle:
 movw r1, #0x0000
 movw r1, #0x7fff
 movw r1, #0x8000
 movw r1, #0xffff
 ldr r2, [r0, #0]
 ldr r2, [r0, #60]
 strh r1, [r2]
 bx lr
