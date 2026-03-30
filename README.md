# Copmile-time Brainfuck interpreter
It is well known that <i><b>C++ templates</b></i> are <b><i>Turing complete</b></i>. 
Hence we can implement any computable function using only templates. 
Of course this function will be completely evaluated in compile time. 

In this project I've pushed this technique to the limit and implemented intepreter for <i><b>Brainfuck*</i></b> 
using exclusively C++ templates.



<i>*Brainfuck is an extremely short Turing-complete language that consists of a stack, pointer and of eight commands:
- ```+\-``` - increment\decrement current value
- ```>\<``` - move the pointer forward\backwards
- ```[``` - if current value is 1, go further, otherwise go forward to the corresponding ```]```
- ```]``` - if current value is 0, go further, otherwise go backwards to the corresponding ```[```.
- ```.``` - print current value
- ```,``` - overwrite current value with value from keyboard
</i>
