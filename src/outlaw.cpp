#include "../include/outlaw.h"
#include "../include/orc.h"
#include "../include/werewolf.h"

OutlawVisitor::OutlawVisitor(std::shared_ptr<Outlaw> self) : self(self) {}

bool OutlawVisitor::visit(std::shared_ptr<Outlaw> other) {
    // Разбойник vs Разбойник - оба выживают
    self->fight_notify(other, false);
    return false;
}

bool OutlawVisitor::visit(std::shared_ptr<Orc> other) {
    // Орк убивает разбойника (разбойник проигрывает)
    self->fight_notify(other, false);
    return false;
}

bool OutlawVisitor::visit(std::shared_ptr<Werewolf> other) {
    // Разбойник убивает оборотня
    self->fight_notify(other, true);
    return true;
}

Outlaw::Outlaw(int x, int y) : NPC(OutlawType, x, y) {}
Outlaw::Outlaw(std::istream &is) : NPC(OutlawType, is) {}

void Outlaw::print(){
    std::cout << *this;
}

void Outlaw::save(std::ostream &os){
    os << OutlawType << std::endl;
    NPC::save(os);
}

bool Outlaw::accept(std::shared_ptr<IVisitor> visitor){
    return visitor->visit(std::static_pointer_cast<Outlaw>(shared_from_this()));
}

std::ostream &operator<<(std::ostream &os, Outlaw &outlaw){
    os << "outlaw: " << *static_cast<NPC *>(&outlaw) << std::endl;
    return os;
}