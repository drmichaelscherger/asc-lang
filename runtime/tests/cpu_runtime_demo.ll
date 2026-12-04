declare ptr @asc_init(i64)
declare ptr @asc_alloc_i64(ptr)
declare void @asc_broadcast_i64(ptr, ptr, i64)
declare void @asc_search_gt_i64(ptr, ptr, i64)
declare i64 @asc_count_responders(ptr)
declare void @asc_finalize(ptr)
declare i32 @printf(ptr, ...)

@format = private unnamed_addr constant [20 x i8] c"Responders: %d, %d\0A\00"

define i32 @main() {
entry:
  %ctx = call ptr @asc_init(i64 4)
  %ctx_failed = icmp eq ptr %ctx, null
  br i1 %ctx_failed, label %fail, label %allocate

allocate:
  %field = call ptr @asc_alloc_i64(ptr %ctx)
  %field_failed = icmp eq ptr %field, null
  br i1 %field_failed, label %cleanup_failed, label %run

run:
  call void @asc_broadcast_i64(ptr %ctx, ptr %field, i64 42)
  call void @asc_search_gt_i64(ptr %ctx, ptr %field, i64 10)
  %above_ten = call i64 @asc_count_responders(ptr %ctx)
  call void @asc_search_gt_i64(ptr %ctx, ptr %field, i64 42)
  %above_forty_two = call i64 @asc_count_responders(ptr %ctx)

  %first = trunc i64 %above_ten to i32
  %second = trunc i64 %above_forty_two to i32
  call i32 (ptr, ...) @printf(ptr @format, i32 %first, i32 %second)
  call void @asc_finalize(ptr %ctx)
  %first_ok = icmp eq i64 %above_ten, 4
  %second_ok = icmp eq i64 %above_forty_two, 0
  %passed = and i1 %first_ok, %second_ok
  %exit_code = select i1 %passed, i32 0, i32 1
  ret i32 %exit_code

cleanup_failed:
  call void @asc_finalize(ptr %ctx)
  br label %fail

fail:
  ret i32 1
}
