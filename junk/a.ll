define i64 @asc_add() {
  %t0 = add i64 20, 2
  %t1 = mul i64 %t0, 3
  ret i64 %t1
}

declare i32 @printf(ptr, ...)

@.str = private unnamed_addr constant [12 x i8] c"Value: %ld\0A\00", align 1

define i32 @main() {
  %sum = call i64 @asc_add()
  %retval = call i32 (ptr, ...) @printf(ptr @.str, i64 %sum)
  ret i32 0
}

