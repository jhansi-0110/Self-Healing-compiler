  counter = 0
  sum = 0
L0:
  t0 = counter < 10
  if_false t0 goto L1
  t1 = sum + counter
  sum = t1
  t2 = counter + 1
  counter = t2
  goto L0
L1:
  return sum
