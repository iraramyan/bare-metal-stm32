# Chapter 2: Clocks
You've probably seen a function such as `clock_init()` or `clock_setup()` in startup codes, called before `main()`. It's purpose is to set up the MCU's system clock.
But why do we need to configure a clock in the first place? Without a clock, the processor cannot execute instrucitons. Yet in the previous chapter, writing our own startup code, we didn't initialize any clock and everything still worked. So...how?
In this chapter we will discuss clocks, what they are, why we need them and write our own clock setup.

