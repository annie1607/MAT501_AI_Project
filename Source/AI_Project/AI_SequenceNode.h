#pragma once

#include "AI_Node.h"

class FAI_SequenceNode : public FAI_Node
{
private:

    // stores the nodes that run in order
    TArray<TSharedPtr<FAI_Node>> Children;

    // keeps track of which child is currently running
    int32 CurrentChildIndex = 0;

public:

    // add another node to the sequence
    void AddChild(TSharedPtr<FAI_Node> Child)
    {
        Children.Add(Child);
    }

    virtual EAI_NodeStatus Execute() override
    {
        while (CurrentChildIndex < Children.Num())
        {
            EAI_NodeStatus Status =
                Children[CurrentChildIndex]->Execute();

            // wait if the current node is still running
            if (Status == EAI_NodeStatus::Running)
            {
                return EAI_NodeStatus::Running;
            }

            // stop the sequence if a node fails
            if (Status == EAI_NodeStatus::Failure)
            {
                Reset();
                return EAI_NodeStatus::Failure;
            }

            // move on to the next node
            CurrentChildIndex++;
        }

        // reset once every node has succeeded
        Reset();
        return EAI_NodeStatus::Success;
    }

    virtual void Reset() override
    {
        CurrentChildIndex = 0;

        // reset all child nodes as well
        for (TSharedPtr<FAI_Node>& Child : Children)
        {
            Child->Reset();
        }
    }
};