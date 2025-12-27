savedcmd_My_Kernel_2.mod := printf '%s\n'   My_Kernel_2.o | awk '!x[$$0]++ { print("./"$$0) }' > My_Kernel_2.mod
