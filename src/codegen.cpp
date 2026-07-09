#include "codegen.h"
#include <sstream>
#include <stdexcept>

void Codegen::emit(const std::string& line) {
    output_ += "    " + line + "\n";
}

void Codegen::emitMov(long long value) {
    if (value == 0) {
        emit("eor  x0, x0, x0");
        return;
    }
    unsigned long long v = value;
    bool first = true;
    int shift = 0;
    while (v != 0) {
        unsigned hunk = v & 0xFFFF;
        if (hunk != 0) {
            if (first) {
                emit("movz x0, #" + std::to_string(hunk) +
                     (shift > 0 ? ", lsl #" + std::to_string(shift) : ""));
                first = false;
            } else {
                emit("movk x0, #" + std::to_string(hunk) +
                     ", lsl #" + std::to_string(shift));
            }
        }
        v >>= 16;
        shift += 16;
    }
}

void Codegen::genExpr(const Expr& expr) {
    if (auto* n = dynamic_cast<const NumberExpr*>(&expr)) {
        emitMov(n->value);
    } else if (auto* v = dynamic_cast<const VarExpr*>(&expr)) {
        usedVars_.insert(v->name);
        emit("adrp x9, _" + v->name + "@PAGE");
        emit("add  x9, x9, _" + v->name + "@PAGEOFF");
        emit("ldr  x0, [x9]");
    } else if (auto* u = dynamic_cast<const UnaryExpr*>(&expr)) {
        genExpr(*u->operand);
        if (u->op == '-') {
            emit("neg  x0, x0");
        }
    } else if (auto* b = dynamic_cast<const BinaryExpr*>(&expr)) {
        genExpr(*b->left);
        emit("str  x0, [sp, #-16]!");
        genExpr(*b->right);
        emit("ldr  x1, [sp], #16");
        switch (b->op) {
            case BinOp::Add: emit("add  x0, x1, x0"); break;
            case BinOp::Sub: emit("sub  x0, x1, x0"); break;
            case BinOp::Mul: emit("mul  x0, x1, x0"); break;
            case BinOp::Div: emit("sdiv x0, x1, x0"); break;
        }
    }
}

void Codegen::genStmt(const Stmt& stmt) {
    if (auto* a = std::get_if<AssignStmt>(&stmt)) {
        genExpr(*a->expr);
        usedVars_.insert(a->var);
        emit("adrp x9, _" + a->var + "@PAGE");
        emit("add  x9, x9, _" + a->var + "@PAGEOFF");
        emit("str  x0, [x9]");
    } else if (auto* p = std::get_if<PrintStmt>(&stmt)) {
        genExpr(*p->expr);
        emit("str  x0, [sp, #-16]!");
        emit("adrp x0, _fmt@PAGE");
        emit("add  x0, x0, _fmt@PAGEOFF");
        emit("bl   _printf");
        emit("add  sp, sp, #16");
    }
}

std::string Codegen::generate(const Program& prog) {
    output_.clear();
    usedVars_.clear();

    // Text section
    output_ += "\t.section\t__TEXT,__text\n";
    output_ += "\t.globl\t_main\n";
    output_ += "\t.p2align\t2\n";
    output_ += "_main:\n";
    emit("stp  x29, x30, [sp, #-16]!");
    emit("mov  x29, sp");

    for (const auto& stmt : prog) {
        genStmt(stmt);
    }

    emit("mov  w0, #0");
    emit("ldp  x29, x30, [sp], #16");
    emit("ret");

    // Data section
    output_ += "\n\t.section\t__DATA,__data\n";
    output_ += "\t.p2align\t3\n";
    for (const auto& var : usedVars_) {
        output_ += "_" + var + ":\n";
        output_ += "\t.quad\t0\n";
    }
    output_ += "_fmt:\n";
    output_ += "\t.asciz\t\"%lld\\n\"\n";

    return output_;
}
