#include "editor_map_validation.hpp"
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace thandor;
static void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(int argc,char** argv)try{
 auto field=FieldGrid::create(59,83,0,0);
 const auto make=[&](uint32_t id,uint32_t x,uint32_t y){LevelPlacement p;p.army_asset_id=id;const auto& cell=field.at(x,y);p.set_render_position_q12(cell.world_x_q12,cell.world_y_q12);return p;};
 std::vector<LevelPlacement> placements{make(814,20,30),make(811,28,40),make(330,14,18),make(332,16,20),make(137,15,15)};
 auto result=editor::validate_resource_deposit_flags(field,placements);
 check(result.checked==2&&result.issues.size()==2,"must check only deposit objects, not extractors or units");
 check(result.issues[0].cell_x==20&&result.issues[0].cell_y==30,"LEV axes transposed in resource validator");
 check(result.issues[0].audit.required_support_mask==0x800&&result.issues[1].audit.required_support_mask==0x1000,"wrong resource masks");
 field.at(20,30).flags_and_material|=0x80000800U;field.at(28,40).flags_and_material|=0x80001000U;
 check(editor::validate_resource_deposit_flags(field,placements).issues.empty(),"hard-blocked but correctly flagged resource reported");
 field.at(20,30).flags_and_material^=0x1800U;
 result=editor::validate_resource_deposit_flags(field,placements);
 check(result.issues.size()==1&&result.issues.front().placement_index==0,"wrong resource bit must not satisfy matching resource");
 placements.push_back(make(815,20,30));
 check(editor::validate_resource_deposit_flags(field,placements).issues.size()==2,"resource alias skipped");
 LevelPlacement outside;outside.army_asset_id=814;outside.set_render_position_q12(0x1000000,0x1000000);placements.push_back(outside);
 const auto before=field.serialize();
 check(editor::validate_resource_deposit_flags(field,placements).checked==3,"outside record treated as missing terrain flag");
 check(field.serialize()==before,"validator mutated the field");
 const auto five_slot_legacy=editor::validate_faction_slots({5U,5U},5U,0U);
 check(five_slot_legacy.has_warning()&&five_slot_legacy.default_is_last&&
       five_slot_legacy.other_legacy_human_slots==0x1EU,"five-faction legacy human default was missed");
 const auto fixed=editor::validate_faction_slots({1U,5U},1U,1U);
 check(!fixed.has_warning(),"normal one-human five-faction setup was flagged");
 const auto explicit_last=editor::validate_faction_slots({1U,5U},5U,5U);
 check(explicit_last.default_is_last&&explicit_last.other_legacy_human_slots==2U,
       "explicit default was conflated with the legacy human slot count");
 check(editor::validate_faction_slots({7U,5U},5U,0U).invalid_counts,"invalid LEV counts passed validation");
 using Filter=editor::MapValidationFilter;
 editor::MapValidationEntry row;
 check(!editor::matches_map_validation(row,Filter::Errors),"clean map appeared in the error list");
 row.report.factions=five_slot_legacy;
 check(!editor::matches_map_validation(row,Filter::Errors)&&
       editor::matches_map_validation(row,Filter::FactionWarnings),"legacy slot advisory hid actionable errors");
 row.report.factions=editor::validate_faction_slots({1U,5U},1U,6U);
 check(editor::matches_map_validation(row,Filter::Errors)&&
       editor::matches_map_validation(row,Filter::FactionErrors),"invalid default faction was hidden");
 row.report.factions=fixed;
 row.report.resources=result;
 check(editor::matches_map_validation(row,Filter::Errors)&&
       editor::matches_map_validation(row,Filter::Resources),"missing resource flag was hidden");
 row.report.resources={};
 row.report.factories.push_back({1U,301U,2U,std::nullopt,FactoryExitStatus::BlockedLane});
 check(editor::matches_map_validation(row,Filter::Errors)&&
       editor::matches_map_validation(row,Filter::Factories),"blocked factory was hidden");
 row.report={};
 row.load_error="Unreadable fixture";
 check(editor::matches_map_validation(row,Filter::Errors)&&
       editor::matches_map_validation(row,Filter::Unreadable),"unreadable map was hidden");
 const editor::ValidationPlacementTarget resource_target{0,814U,FogPreviewCell{20U,30U},std::nullopt};
 check(editor::resolve_validation_placement(field,placements,resource_target)==0U,
       "could not select scanned resource object");
 auto changed=placements;
 std::swap(changed[0],changed[1]);
 check(editor::resolve_validation_placement(field,changed,resource_target)==1U,
       "reordered placement selected the wrong resource object");
 changed.erase(changed.begin()+1);
 check(!editor::resolve_validation_placement(field,changed,resource_target),
       "deleted placement resolved to an unrelated object");
 auto same_arm=make(301,20,30);
 same_arm.faction_index=2U;
 std::array factories{same_arm,same_arm};
 factories.front().faction_index=1U;
 const editor::ValidationPlacementTarget factory_target{0,301U,FogPreviewCell{20U,30U},2U};
 check(editor::resolve_validation_placement(field,factories,factory_target)==1U,
       "factory navigation ignored the owner faction");
 std::cout<<"PASS resource object scope, matching bits, axis order, blocked terrain, aliases, outside scope, read-only\n";
 if(argc>1){const auto c=AssetCatalog::scan_archive_root(argv[1]);for(const auto& g:c.map_groups()){
  auto d=MapDocument::open(c,g);const auto report=editor::validate_map(c,d);
  const auto& audit=report.resources;
  std::cout<<"MAP "<<g.level_path<<" deposits="<<audit.checked<<" missing_flags="<<audit.issues.size()
           <<" default_player="<<report.factions.default_player<<" factories="<<report.factory_count
           <<" exit_issues="<<report.factories.size()<<'\n';
  if(g.level_path=="level/asgard.lev")check(audit.checked==21&&audit.issues.empty(),"Asgard stock deposit validation regression");
  if(g.level_path=="level/lucas03.lev")check(report.factions.default_is_last&&report.factions.default_player==5U,
      "Lucas03's fifth-faction default was missed");
 }}
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
