 // SSR qualification uses durable campaign routes, never the monster's sex.
 unsigned ssrBirths=0;
 for(unsigned order=0;order<2;++order)for(unsigned cut=0;cut<32;++cut){
  Peer x(45000+order*100+cut,order?56:38),y(46000+order*100+cut,order?38:56);x.other=&y;y.other=&x;
  x.game.chapter.branch=order?2:1;y.game.chapter.branch=order?1:2;
  x.game.monsters[0].sex=0;y.game.monsters[0].sex=1;x.game.monsters[0].spellHistory|=1u;sealState(x.game);sealState(y.game);
  hw::LinkPassport px,py;assert(hw::exportPassport(x.game,x.archive,0,px)&&hw::exportPassport(y.game,y.archive,0,py));
  assert(hw::linkBreedPairReason(px,py,1,1));assert(hw::linkBreedPairReason(px,py,0,0));
  assert(!hw::linkBreedPairReason(px,py,x.game.chapter.branch,y.game.chapter.branch));
  hw::LinkRuntime rx(x.game,x.profile,x.archive,x.io()),ry(y.game,y.profile,y.archive,y.io());x.runtime=&rx;y.runtime=&ry;connect(x,y);
  const auto foodX=x.game.inventory.food,foodY=y.game.inventory.food;
  assert(rx.action(hw::LinkOp::InviteBreed,0,0));pump(x,y);assert(ry.action(hw::LinkOp::AcceptInvite,0,0));pump(x,y);
  assert(rx.action(hw::LinkOp::Offer,0,0)&&ry.action(hw::LinkOp::Offer,0,0));pump(x,y);
  assert(rx.view().breedValid&&ry.view().breedValid&&rx.view().childSpecies==58&&ry.view().childSpecies==58&&(rx.view().availableInherited&1u)&&(ry.view().availableInherited&1u));
  assert(rx.action(hw::LinkOp::ReviewInherited,0,0)&&ry.action(hw::LinkOp::ReviewInherited,0,0));
  assert(rx.action(hw::LinkOp::ConfirmTrade,0,0)&&ry.action(hw::LinkOp::ConfirmTrade,0,0));pump(x,y,cut);
  x.on=y.on=false;x.inbox.clear();y.inbox.clear();assert(x.trade.load(x.game.gameUuid)&&y.trade.load(y.game.gameUuid));
  hw::LinkRuntime nx(x.game,x.profile,x.archive,x.io()),ny(y.game,y.profile,y.archive,y.io());x.runtime=&nx;y.runtime=&ny;
  assert(nx.action(hw::LinkOp::Host,0,0,789)&&ny.action(hw::LinkOp::Join,0,0,987));pump(x,y);assert(nx.action(hw::LinkOp::AcceptPeer,0,0));pump(x,y,120);
  assert(!x.trade.pending()&&!y.trade.pending());const bool born=isEgg(x.game.monsters[0]);assert(born==isEgg(y.game.monsters[0]));
  if(born){++ssrBirths;assert(x.game.monsters[0].species==58&&y.game.monsters[0].species==58&&(x.game.monsters[0].spellHistory&1u)&&(y.game.monsters[0].spellHistory&1u));assert(x.game.inventory.food+1==foodX&&y.game.inventory.food+1==foodY);assert(x.trade.value().hostBranch==(order?2:1)&&x.trade.value().guestBranch==(order?1:2));}
  else assert(x.game.inventory.food==foodX&&y.game.inventory.food==foodY);
  assert(validateState(x.game)&&validateState(y.game));assert(validateFamilyState(x.game,x.archive)==ArchiveStatus::Ok&&validateFamilyState(y.game,y.archive)==ArchiveStatus::Ok);
 }
 assert(ssrBirths>0);
 // A released 22-species Hello is rejected before decoding Chapter Two fields.
 {Peer x(47000),y(47001);x.other=&y;y.other=&x;hw::LinkRuntime rx(x.game,x.profile,x.archive,x.io());x.runtime=&rx;assert(rx.action(hw::LinkOp::Host,7,0,123));y.on=true;y.code=7;
  hw::LinkWriter hello;hello.n(1,4);hello.uuid(y.game.gameUuid);hello.n(456,8);hello.raw(y.profile.playerName,20);hello.n(125,4);hello.n(22,1);hello.n(kSpellCount,1);hello.n(sizeof(Monster),2);hello.n(0,1);
  hw::LinkWriter packet;packet.n(0x334c5745,4);packet.n(1,1);packet.n(1,4);packet.n(0,8);packet.n(hello.b.size(),4);packet.raw(hello.b.data(),hello.b.size());packet.n(hw::crc32(packet.b.data(),packet.b.size()),4);x.inbox.push_back(packet.b);rx.tick(1);assert(rx.view().page==hw::LinkPage::Error&&std::strstr(rx.view().detail,"Update both watches"));}
 puts("PASS 64 cross-route SSR reconnect boundaries, both host roles, one egg each, permanent route escrow and old-peer update error");
