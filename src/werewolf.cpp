#include "../include/werewolf.h"
#include "../include/outlaw.h"
#include "../include/orc.h"

// Реализация WerewolfVisitor
WerewolfVisitor::WerewolfVisitor(std::shared_ptr<Werewolf> self) : self(self) {}

bool WerewolfVisitor::visit(std::shared_ptr<Outlaw> other) {
    // Оборотень убивает разбойника
    self->fight_notify(other, true);
    return true;
}

bool WerewolfVisitor::visit(std::shared_ptr<Orc> other) {
    // Оборотень vs Орк - оба выживают
    self->fight_notify(other, false);
    return false;
}

bool WerewolfVisitor::visit(std::shared_ptr<Werewolf> other) {
    // Оборотень vs Оборотень - оба выживают
    self->fight_notify(other, false);
    return false;
}

// Реализация Werewolf
Werewolf::Werewolf(int x, int y) : NPC(WerewolfType, x, y) {}
Werewolf::Werewolf(std::istream &is) : NPC(WerewolfType, is) {}

void Werewolf::print(){
    std::cout << *this;
}

void Werewolf::save(std::ostream &os){
    os << WerewolfType << std::endl;
    NPC::save(os);
}

bool Werewolf::accept(std::shared_ptr<IVisitor> visitor){
    return visitor->visit(std::static_pointer_cast<Werewolf>(shared_from_this()));
}

std::ostream &operator<<(std::ostream &os, Werewolf &werewolf){
    os << "werewolf: " << *static_cast<NPC *>(&werewolf) << std::endl;
    return os;
}