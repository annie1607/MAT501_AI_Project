#pragma once

#include "CoreMinimal.h"

// the three possible results of a behaviour tree node
enum class EAI_NodeStatus
{
    Success,
    Failure,
    Running
};

class FAI_Node
{
public:

    virtual ~FAI_Node() = default;

    // each node has its own execution logic
    virtual EAI_NodeStatus Execute() = 0;

    // used by nodes that need to reset their state
    virtual void Reset()
    {
    }
};