; ModuleID = 'even_sum.bc'
source_filename = "even_sum"

define i64 @evensum(i64 %0) {
entry:
  %1 = alloca i64, align 8
  store i64 0, ptr %1, align 4
  %2 = alloca i64, align 8
  store i64 0, ptr %2, align 4
  br label %while

while:                                            ; preds = %while, %entry
  %i_val = load i64, ptr %1, align 4
  %sum_val = load i64, ptr %2, align 4
  %i_plus_2 = add i64 %i_val, 2
  %sum_plus_i = add i64 %sum_val, %i_val
  store i64 %i_plus_2, ptr %1, align 4
  store i64 %sum_plus_i, ptr %2, align 4
  %i_val1 = load i64, ptr %1, align 4
  %"Compare i with n" = icmp sle i64 %i_val1, %0
  br i1 %"Compare i with n", label %while, label %exitblock

exitblock:                                        ; preds = %while
  %sum_val2 = load i64, ptr %2, align 4
  ret i64 %sum_val2
}
