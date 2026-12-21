
#pragma once

#include "AI_Node.h"

class FAI_SelectorNode : public FAI_Node
{
private:

    TArray<TSharedPtr<FAI_Node>> Children;

public:

    void AddChild(TSharedPtr<FAI_Node> Child)
    {
        Children.Add(Child);
    }

    virtual EAI_NodeStatus Execute() override
    {
        // Reactive selector
        // Always evaluate children from highest priority to lowest.
        for (TSharedPtr<FAI_Node>& Child : Children)
        {
            if (!Child.IsValid())
            {
                continue;
            }

            EAI_NodeStatus Status = Child->Execute();

            if (Status == EAI_NodeStatus::Running)
            {
                // Keep this child's internal state.
                // Re-evaluate higher-priority children next tick.
                return EAI_NodeStatus::Running;
            }

            if (Status == EAI_NodeStatus::Success)
            {
                Reset();
                return EAI_NodeStatus::Success;
            }

            // This child failed. Reset it and try the next priority.
            Child->Reset();
        }

        Reset();
        return EAI_NodeStatus::Failure;
    }

    virtual void Reset() override
    {
        for (TSharedPtr<FAI_Node>& Child : Children)
        {
            if (Child.IsValid())
            {
                Child->Reset();
            }
        }
    }
};
