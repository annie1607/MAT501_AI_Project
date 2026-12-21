#pragma once

#include "CoreMinimal.h"
#include "AI_Node.h"

class FAI_BehaviourTree
{
private:

    // the first node of the behaviour tree
    TSharedPtr<FAI_Node> RootNode;

public:

    // set the starting node of the tree
    void SetRoot(TSharedPtr<FAI_Node> NewRoot)
    {
        RootNode = NewRoot;
    }

    // run the tree from its root node
    EAI_NodeStatus Tick()
    {
        if (!RootNode.IsValid())
        {
            return EAI_NodeStatus::Failure;
        }

        return RootNode->Execute();
    }

    // reset all nodes when needed
    void Reset()
    {
        if (RootNode.IsValid())
        {
            RootNode->Reset();
        }
    }
};