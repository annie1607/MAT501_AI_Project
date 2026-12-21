#pragma once

#include "AI_Node.h"
#include <functional>

class FAI_ConditionNode : public FAI_Node
{
private:

    // stores the condition that needs to be checked
    std::function<bool()> Condition;

public:

    explicit FAI_ConditionNode(std::function<bool()> InCondition)
        : Condition(InCondition)
    {
    }

    virtual EAI_NodeStatus Execute() override
    {
        // return success if the condition is true
        if (Condition && Condition())
        {
            return EAI_NodeStatus::Success;
        }

        return EAI_NodeStatus::Failure;
    }
};