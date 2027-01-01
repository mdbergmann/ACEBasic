OPTION 2-
REM Test: long multiply, divide and modulo through the runtime library.
REM OPTION 2- makes the compiler call lmul, lmulu, ace_ldiv and ace_lrem
REM (lmath.s) instead of emitting 68020 instructions.

LONGINT a, b

REM === Multiplication ===
a = 100000 : b = 50
ASSERT a * b = 5000000, "100000 * 50"
a = -70000 : b = 30000
ASSERT a * b = -2100000000, "-70000 * 30000"
a = -4 : b = -5
ASSERT a * b = 20, "-4 * -5"
a = 0 : b = 99999
ASSERT a * b = 0, "0 * 99999"

REM === Division, divisor fits a word ===
a = 1000000 : b = 7
ASSERT a \ b = 142857, "1000000 \ 7"
ASSERT a MOD b = 1, "1000000 MOD 7"
a = 2147483647 : b = 1
ASSERT a \ b = 2147483647, "2147483647 \ 1"
b = 65535
ASSERT a \ b = 32768, "2147483647 \ 65535"
ASSERT a MOD b = 32767, "2147483647 MOD 65535"

REM === Division, divisor larger than a word ===
b = 65536
ASSERT a \ b = 32767, "2147483647 \ 65536"
ASSERT a MOD b = 65535, "2147483647 MOD 65536"
a = 2000000000 : b = 123456
ASSERT a \ b = 16200, "2000000000 \ 123456"
ASSERT a MOD b = 12800, "2000000000 MOD 123456"
a = 100000 : b = 200000
ASSERT a \ b = 0, "100000 \ 200000"
ASSERT a MOD b = 100000, "100000 MOD 200000"

REM === Signs: truncate toward zero, remainder follows the dividend ===
a = -100003 : b = 10
ASSERT a \ b = -10000, "-100003 \ 10"
ASSERT a MOD b = -3, "-100003 MOD 10"
a = 100003 : b = -10
ASSERT a \ b = -10000, "100003 \ -10"
ASSERT a MOD b = 3, "100003 MOD -10"
a = -100003
ASSERT a \ b = 10000, "-100003 \ -10"
ASSERT a MOD b = -3, "-100003 MOD -10"

REM === Array indexing (lmulu) ===
DIM n&(20, 30)
FOR i = 0 TO 20
  FOR j = 0 TO 30
    n&(i, j) = i * 100 + j
  NEXT
NEXT
ASSERT n&(0, 30) = 30, "n(0,30)"
ASSERT n&(13, 7) = 1307, "n(13,7)"
ASSERT n&(20, 30) = 2030, "n(20,30)"

PRINT "long_muldiv ok"
