#pragma once
#include "family_archive.hpp"
#include <algorithm>
#include <map>
#include <vector>
namespace hearthwild {
// Verify every ancestor, not just a monster's generic breeding bonus. A wild
// Dewdrop has depth zero. The shortest branch sets the pure-family depth.
template<class Read> unsigned pureSlimeDepth(EntityId root,Read read,bool* complete=nullptr){
 if(complete)*complete=true;
 std::map<EntityId,FamilyNode> nodes;std::vector<EntityId> todo{root};
 while(!todo.empty()){auto id=todo.back();todo.pop_back();if(nodes.count(id))continue;FamilyNode n{};if(!id||read(id,n)!=ArchiveStatus::Ok||n.id!=id||bool(n.parentA)!=bool(n.parentB)||n.parentA>=id||n.parentB>=id||(n.parentA&&n.parentA==n.parentB)){if(complete)*complete=false;return 0;}if(n.species!=0)return 0;nodes.emplace(id,n);if(n.parentA){todo.push_back(n.parentA);todo.push_back(n.parentB);}}
 std::map<EntityId,unsigned> depth;for(const auto& entry:nodes){const auto& n=entry.second;if(!n.parentA){depth[n.id]=0;continue;}auto a=depth.find(n.parentA),b=depth.find(n.parentB);if(a==depth.end()||b==depth.end())return 0;depth[n.id]=std::min(10u,1+std::min(a->second,b->second));}return depth[root];
}
}
