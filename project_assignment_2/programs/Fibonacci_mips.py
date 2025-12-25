#Program for Fibonacci
a=0
b=1
n = int(input())
if n<=2:
    print(n-1)
else:
    for I in range(n-1):
        fib = a+b
        a = b
        b = fib
    print(fib)
