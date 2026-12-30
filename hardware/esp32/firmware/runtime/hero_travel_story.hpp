#pragma once
namespace hw {
inline bool heroTravelBranch(unsigned avatar,unsigned town){return (avatar==0&&town==1)||(avatar==1&&town==2);}
inline const char* wreckObservation(unsigned avatar,unsigned town){
 if(!heroTravelBranch(avatar,town))return "It looks broken.";
 return town==1?"It looks broken.\n\nBeyond the cracked cockpit, a faded star chart points past the mountains. Someone in Copperbell may know its story.":"It looks broken.\n\nThrough a cloudy porthole, an old sea chart disappears beneath the waves. Someone in Mossmarket may know its story.";
}
inline const char* heroTravelHint(unsigned avatar,unsigned source){
 if(avatar==0&&source==4)return "The old ship? Ticktock kept its star charts when everyone else called it scrap. Maybe your companions could help us understand it one day.";
 if(avatar==1&&source==6)return "That submarine has been on the cradle longer than the nursery's been open. Reed still remembers the sea routes. Perhaps your companions could help us find them again.";
 if(avatar==0&&source==6)return "Sailors tell of a girl who befriended monsters and rebuilt a submarine to search for Gondwanaland. I wonder how far she has travelled.";
 if(avatar==1&&source==4)return "The makers tell of a boy who befriended monsters and rebuilt a spaceship to search for Gondwanaland. Perhaps he is still following the stars.";
 return "";
}
}
