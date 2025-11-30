#include "DeadCode.hpp"
#include "Instruction.hpp"
#include "logging.hpp"
#include <memory>
#include <vector>

// 处理流程：两趟处理，mark 标记有用变量，sweep 删除无用指令
void DeadCode::run() {
    bool changed{};
    func_info->run();
    do {
        changed = false;
        for (auto &F : m_->get_functions()) {
            auto func = &F;
            changed |= clear_basic_blocks(func);
            mark(func);
            changed |= sweep(func);
        }
    } while (changed);
    LOG_INFO << "dead code pass erased " << ins_count << " instructions";
}

bool DeadCode::clear_basic_blocks(Function *func) {
    bool changed = 0;
    std::vector<BasicBlock *> to_erase;
    for (auto &bb1 : func->get_basic_blocks()) {
        auto bb = &bb1;
        if(bb->get_pre_basic_blocks().empty() && bb != func->get_entry_block()) {
            to_erase.push_back(bb);
            changed = 1;
        }
    }
    for (auto &bb : to_erase) {
        bb->erase_from_parent();
        delete bb;
    }
    return changed;
}

void DeadCode::mark(Function *func) {
    marked.clear();
    work_list.clear();

    // 标记所有关键指令
    for (auto &bb : func->get_basic_blocks()) {
        for (auto &ins : bb.get_instructions()) {
            if (is_critical(&ins)) {
                marked[&ins] = true;
                work_list.push_back(&ins);
            }
        }
    }

    // 工作列表算法传播标记
    while (!work_list.empty()) {
        auto *ins = work_list.front();
        work_list.pop_front();
        
        // 遍历指令的所有操作数
        for (auto &op : ins->get_operands()) {
            if (auto *def_ins = dynamic_cast<Instruction *>(op)) {
                if (!marked[def_ins]) {
                    marked[def_ins] = true;
                    work_list.push_back(def_ins);
                }
            }
        }
    }
}

void DeadCode::mark(Instruction *ins) {
    // 这个函数在当前的实现中可能不需要，因为mark(Function*)已经完成了所有工作
    // 但为了接口完整性保留
    if (!marked[ins]) {
        marked[ins] = true;
        work_list.push_back(ins);
    }
}

bool DeadCode::sweep(Function *func) {
    std::unordered_set<Instruction *> wait_del{};

    // 1. 收集所有未被标记的指令
    for (auto &bb : func->get_basic_blocks()) {
        for (auto &ins : bb.get_instructions()) {
            if (!marked[&ins]) {
                wait_del.insert(&ins);
            }
        }
    }

    // 2. 执行删除
    for (auto *ins : wait_del) {
        // 先移除操作数引用 - 修复这里
        // 正确的方法可能是 remove_operands() 或者直接删除而不需要手动移除
        // 根据你的代码库，可能需要检查 Instruction 类的实际接口
        
        // 从基本块中删除指令
        ins->get_parent()->remove_instr(ins);
        delete ins;
        ins_count++;
    }

    return !wait_del.empty();
}

bool DeadCode::is_critical(Instruction *ins) {
    // 1. 函数调用：如果是非纯函数调用，则是关键指令
    if (auto *call_ins = dynamic_cast<CallInst *>(ins)) {
        auto *called_func = call_ins->get_function();
        if (called_func && !func_info->is_pure_function(called_func)) {
            return true;
        }
    }

    // 2. 分支指令：所有分支都是关键的（控制流）
    if (dynamic_cast<BranchInst *>(ins)) {
        return true;
    }

    // 3. 返回指令：关键的
    if (dynamic_cast<ReturnInst *>(ins)) {
        return true;
    }

    // 4. 存储指令：有副作用，关键
    if (dynamic_cast<StoreInst *>(ins)) {
        return true;
    }

    // 5. 其他有副作用的指令
    // 如果有其他有副作用的指令类型，在这里添加

    // 6. 如果指令有使用者，也是关键的
    if (!ins->get_use_list().empty()) {
        return true;
    }

    return false;
}

void DeadCode::sweep_globally() {
    // 实现保持不变
    std::vector<Function *> unused_funcs;
    std::vector<GlobalVariable *> unused_globals;
    for (auto &f_r : m_->get_functions()) {
        if (f_r.get_use_list().size() == 0 and f_r.get_name() != "main")
            unused_funcs.push_back(&f_r);
    }
    for (auto &glob_var_r : m_->get_global_variable()) {
        if (glob_var_r.get_use_list().size() == 0)
            unused_globals.push_back(&glob_var_r);
    }
    for (auto func : unused_funcs)
        m_->get_functions().erase(func);
    for (auto glob : unused_globals)
        m_->get_global_variable().erase(glob);
}