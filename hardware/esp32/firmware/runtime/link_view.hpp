#pragma once
#include "link_battle.hpp"
namespace hw {
enum class LinkPage:std::uint8_t {Closed,Hosting,Joining,HostApproval,WaitingApproval,Ready,Invitation,Battle,TradeSelect,TradeReview,TradeWaiting,Recovering,Result,Error};
enum class LinkOp:unsigned {Host,Join,AcceptPeer,Decline,InviteBattle,InviteTrade,AcceptInvite,Attack,Spell,Replace,Offer,ConfirmTrade,End,Resume,InviteBreed,SelectInherited,ChangeOffer,ReviewInherited,SetGiftTier,Switch};
struct LinkView {LinkPage page=LinkPage::Closed;unsigned revision=0,code=0,side=0;bool hosting=false,trade=false,localConfirmed=false,peerConfirmed=false,breeding=false,breedValid=false,needsSpellChoice=false,spellsReviewed=false;std::uint8_t childSpecies=255,giftTier=0,peerGiftTier=0,peerBranch=0;hearthwild::SpellMask availableInherited=0,inherited=0;char peer[20]{},detail[120]{};hearthwild::Monster localOffer{},peerOffer{};bool hasLocalOffer=false,hasPeerOffer=false;LinkBattle battle{};};
}
