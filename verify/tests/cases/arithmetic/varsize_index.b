REM Test: indexing of multi-dimensional arrays with runtime dimensions.
REM The generated code keeps values in d2 across calls to lmulu (lmath.s),
REM so this fails if lmulu does not preserve that register.

SHORTINT a, b, c, i, j, k
LONGINT bad

a = 4 : b = 6 : c = 5
DIM n&(a, b, c)

FOR i = 0 TO a
  FOR j = 0 TO b
    FOR k = 0 TO c
      n&(i, j, k) = i * 100 + j * 10 + k
    NEXT
  NEXT
NEXT

bad = 0
FOR i = 0 TO a
  FOR j = 0 TO b
    FOR k = 0 TO c
      IF n&(i, j, k) <> i * 100 + j * 10 + k THEN bad = bad + 1
    NEXT
  NEXT
NEXT
ASSERT bad = 0, "3D array elements should keep their values"

PRINT "varsize_index ok"
