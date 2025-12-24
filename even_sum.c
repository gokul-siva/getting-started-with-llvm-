#include <llvm-c/Core.h>
#include <llvm-c/ExecutionEngine.h>
#include <llvm-c/Target.h>
#include <llvm-c/Analysis.h>
#include <llvm-c/BitWriter.h>

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

// g++ even_sum.c   $(~/llvm-project/build-debug/bin/llvm-config --cflags --ldflags --libs all)   -lz -ldl -lpthread   -Wno-deprecated-declarations   -o even_sum

/*
int even_sum(int n) {
    int i = 0;
    int sum = 0;

    do {
        sum += i;
        i += 2;
    } while (i <= n)

    return sum;
}
*/

int main(int argc, char const *argv[]) {
    LLVMInitializeNativeTarget();
    LLVMInitializeNativeAsmParser();
    LLVMInitializeNativeAsmPrinter();
    LLVMLinkInMCJIT();

    LLVMModuleRef module = LLVMModuleCreateWithName("even_sum");
    LLVMBuilderRef builder = LLVMCreateBuilder();

    LLVMTypeRef params[] = {LLVMInt64Type()};
    LLVMTypeRef ret_type = LLVMFunctionType(LLVMInt64Type(), params, 1, 0);

    LLVMValueRef evensum = LLVMAddFunction(module, "evensum", ret_type);

    LLVMBasicBlockRef entry = LLVMAppendBasicBlock(evensum, "entry");
    LLVMBasicBlockRef whileblock = LLVMAppendBasicBlock(evensum, "while");
    LLVMBasicBlockRef exitblock = LLVMAppendBasicBlock(evensum, "exitblock");

    LLVMPositionBuilderAtEnd(builder, entry);
    LLVMValueRef n = LLVMGetParam(evensum, 0);

    LLVMValueRef loop_i = LLVMBuildAlloca(builder, LLVMInt64Type(), "");
    LLVMBuildStore(builder, LLVMConstInt(LLVMInt64Type(), 0, 0), loop_i);
    LLVMValueRef sum = LLVMBuildAlloca(builder, LLVMInt64Type(), "");
    LLVMBuildStore(builder, LLVMConstInt(LLVMInt64Type(), 0, 0), sum);
    LLVMBuildBr(builder, whileblock);

    LLVMPositionBuilderAtEnd(builder, whileblock);

    LLVMValueRef i_val = LLVMBuildLoad2(builder, LLVMInt64Type(), loop_i, "i_val");
    LLVMValueRef sum_val = LLVMBuildLoad2(builder, LLVMInt64Type(), sum, "sum_val");
    LLVMValueRef i_new = LLVMBuildAdd(builder, i_val, LLVMConstInt(LLVMInt64Type(), 2, 0), "i_plus_2");
    LLVMValueRef sum_new = LLVMBuildAdd(builder, sum_val, i_val, "sum_plus_i");
    LLVMBuildStore(builder, i_new, loop_i);
    LLVMBuildStore(builder, sum_new, sum);

    i_val = LLVMBuildLoad2(builder, LLVMInt64Type(), loop_i, "i_val");
    LLVMValueRef cmp = LLVMBuildICmp(builder, LLVMIntSLE, i_val, n, "Compare i with n");
    LLVMBuildCondBr(builder, cmp, whileblock, exitblock);

    LLVMPositionBuilderAtEnd(builder, exitblock);
    sum_val = LLVMBuildLoad2(builder, LLVMInt64Type(), sum, "sum_val");
    LLVMBuildRet(builder, sum_val);

    char *error = NULL;
    LLVMVerifyModule(module, LLVMAbortProcessAction, &error);
    LLVMDisposeMessage(error);
    error = NULL;
    
    if (LLVMWriteBitcodeToFile(module, "even_sum.bc") != 0) {
        printf("error in writing bitcode to file.\n");
    }

    LLVMExecutionEngineRef engine;
    LLVMMCJITCompilerOptions options;

    LLVMInitializeMCJITCompilerOptions(&options, sizeof(options));
    options.OptLevel = 2;

    error = NULL;
    if (LLVMCreateMCJITCompilerForModule(
            &engine, module, &options, sizeof(options), &error) != 0)
    {
        fprintf(stderr, "MCJIT error: %s\n", error);
        LLVMDisposeMessage(error);
        abort();
    }

    if (error){
        fprintf(stderr, "error: %s\n", error);
        LLVMDisposeMessage(error);
        exit(EXIT_FAILURE);
    }

    if (argc < 2) {
        printf("usage: %s <number>\n", argv[0]);
        return 1;
    }

    int num = atol(argv[1]);

    int64_t (*fn_ptr)(int64_t) = (int64_t (*)(int64_t)) LLVMGetPointerToGlobal(engine, evensum);

    printf("%" PRId64 "\n", fn_ptr(num));

    LLVMDisposeBuilder(builder);
    LLVMDisposeExecutionEngine(engine);

    return 0;
}