#pragma once

#include "AI_Node.h"
#include <functional>

class FAI_ActionNode : public FAI_Node
{
private:

    // stores the action this node needs to perform
    std::function<EAI_NodeStatus()> Action;

public:

    explicit FAI_ActionNode(std::function<EAI_NodeStatus()> InAction)
        : Action(InAction)
    {
    }

    virtual EAI_NodeStatus Execute() override
    {
        // check if an action was assigned
        if (!Action)
        {
            return EAI_NodeStatus::Failure;
        }

        // run the action and return its result
        return Action();
    }
};