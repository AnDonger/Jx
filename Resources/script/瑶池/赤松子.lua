--description: 赤松子
--author: yichuan
--date: 2004/6/10
--modify:liuying 2005/4/5(加入了他山之石的交换任务)

function main(sel)
			tasks = 
			{
				{"合成物品(新)","dz_new";show=1},
				{"合成物品","dz";show=1},
				{"他山之石","tszs";show=1},
				{"合成宝典","book";show=1},
				{"上古之魂合成","ancient_soul";show=1},
				{"永久绑定说明","binding_info";show=1}
			}
			SayTask(10499,tasks)
end;

function no()
		CloseDialog()
end;

-- 会话和距离由通用窗口接口核实，物品保护和合成规则由本脚本检查。
function dz_new()
	if compound_can_start() ~= 1 then
		return
	end
	CloseDialog()
	OpenNewCompound("OnNewCompound")
end

function dz()
	if compound_can_start() ~= 1 then
		return
	end
	CloseDialog()
	EnchaseItem("OnCompound")
end

function book()
	SayTask("赤松子：你想了解哪一种合成？", {
		{"玉石合成", "yshc";show=1},
		{"宝石合成", "bshc";show=1},
		{"返回", "main";show=1}
	})
end

function ancient_soul()
	Talk(1,"main","赤松子：上古之魂合成尚未适配，请先使用已开放的材料合成。")
end

function binding_info()
	Talk(1,"main","赤松子：永久绑定说明正在核对原始规则，本入口尚未适配。")
end

function  tszs()		--声望换他山之石
	MsgBox(11256,"change","no")	
end;


function   yshc()
		CloseDialog()
		Talk(4,"main",11488,11489,11490,11491)
end;

function   bshc()
		CloseDialog()
		Talk(2,"bshc2",11492,11493)
end;

function  bshc2()
		CloseDialog()
		Talk(1,"main", 11534)
end
function  change()
	if(GetCredit()>=10)then
		DecCredit(10)
		AddNormalItem(3,82,0,1,0,0)
		MsgBox(11257,"no")
	else
		MsgBox(11258,"no")
	end;
end;
-- 材料合成使用原资源表，不在脚本中另列配方、费用或精石概率。
-- 新旧窗口共用事务处理；回调未完成或接口报错，由服务端整次恢复。

function compound_integer(value, default)
	if value == nil or value == "" then
		return default
	end
	local number = tonumber(value)
	if number == nil or number < 0 or number > 2147483647 or number ~= floor(number) then
		return nil
	end
	return number
end

function compound_item_key(genre, detail, particular)
	return format("%d.%d.%d", genre, detail, particular)
end

function compound_descriptor(text, rule_type, script_levels, amulet_levels)
	if text == nil then
		return nil
	end
	local first, last, genre, detail, particular, count, template_level
	if rule_type == 14 then
		first, last, genre, detail, particular, count, template_level =
			strfind(text, "^(0)%.(11)%.(0)%.(1)%[(%d+)%]$")
	end
	if first == nil then
		first, last, genre, detail, particular, count = strfind(text, "^(%d+)%.(%d+)%.(%d+)%.(%d+)$")
	end
	if first == nil then
		return nil
	end
	genre = compound_integer(genre)
	detail = compound_integer(detail)
	particular = compound_integer(particular)
	count = compound_integer(count)
	if detail == nil or particular == nil or count == nil or count < 1 or count > 100000 then
		return nil
	end

	local level
	if genre == 3 then
		level = 0
	elseif genre == 6 and rule_type == 6 then
		level = script_levels[compound_item_key(genre, detail, particular)]
	elseif genre == 0 and count == 1 then
		if rule_type == 6 and detail == 4 then
			-- 法宝的第四段是数量；原窗口允许该法宝已有的1～10档模板。
			local levels = amulet_levels[compound_item_key(genre, detail, particular)]
			if levels ~= nil then
				level = levels.First
			end
		elseif rule_type == 6 and detail == 14 then
			level = 1
		elseif rule_type == 14 and detail == 11 then
			level = compound_integer(template_level)
		end
	end
	if level == nil or level < 0 then
		return nil
	end
	local descriptor = {Genre=genre, Detail=detail, Particular=particular, Count=count, Level=level}
	if genre == 0 and detail == 4 then
		descriptor.Levels = amulet_levels[compound_item_key(genre, detail, particular)]
	end
	return descriptor
end

function compound_script_levels(rows)
	local levels = {}
	for row = 2, getn(rows) do
		local data = rows[row]
		local genre = compound_integer(data[2])
		local detail = compound_integer(data[3])
		local particular = compound_integer(data[4])
		local level = compound_integer(data[12], 1)
		if genre == 6 and detail ~= nil and particular ~= nil and level ~= nil then
			local key = compound_item_key(genre, detail, particular)
			if levels[key] == nil then
				levels[key] = level
			elseif levels[key] ~= level then
				-- 旧配方不写脚本道具等级；同一身份有多档时不能猜测。
				levels[key] = -1
			end
		end
	end
	return levels
end

function compound_amulet_levels(rows)
	local result = {}
	for row = 2, getn(rows) do
		local data = rows[row]
		local genre = compound_integer(data[2])
		local detail = compound_integer(data[3])
		local particular = compound_integer(data[4])
		local level = compound_integer(data[12])
		if genre == 0 and detail == 4 and particular ~= nil and level ~= nil and level >= 1 and level <= 10 then
			local key = compound_item_key(genre, detail, particular)
			if result[key] == nil then
				result[key] = {First=level}
			end
			result[key][level] = 1
			result[key].First = min(result[key].First, level)
		end
	end
	return result
end

function compound_load_rules()
	local version = GetGameVersion()
	if compound_rules ~= nil and compound_version == version then
		return compound_rules
	end
	local base = format("\\settings\\item\\%03d\\", version)
	local source = ReadTabFile(base.."装备合成规则表.txt")
	local money = ReadTabFile(base.."装备合成金钱需求.txt")
	local scripts = ReadTabFile(base.."magicscript.txt")
	local amulets = ReadTabFile(base.."amulet.txt")
	if source == nil or money == nil or scripts == nil or amulets == nil or getn(source) ~= getn(money) then
		WriteLog("赤松子：原始合成规则或费用表加载失败。")
		return nil
	end
	local rules = {}
	local script_levels = compound_script_levels(scripts)
	local amulet_levels = compound_amulet_levels(amulets)
	for row = 2, getn(source) do
		local data = source[row]
		local skill = compound_integer(data[15])
		local rule_type = tonumber(data[16])
		local profession = tonumber(data[18])
		if (rule_type == 6 or rule_type == 14) and skill ~= nil and skill <= 1 and
			(profession == -1 or profession == 0 or profession == 1 or profession == 2) then
			local rule = {}
			rule.ID = compound_integer(data[1])
			rule.Type = rule_type
			rule.Profession = profession
			rule.SourceCount = compound_integer(data[3])
			rule.Rate = compound_integer(data[17])
			rule.Money = compound_integer(money[row][2], 0)
			rule.Target = compound_descriptor(data[14], rule_type, script_levels, amulet_levels)
			local valid = rule.ID ~= nil and rule.ID > 0 and tonumber(money[row][1]) == rule.ID and
				rule.SourceCount ~= nil and rule.SourceCount >= 1 and rule.SourceCount <= 9 and
				rule.Rate ~= nil and rule.Rate <= 100 and rule.Money ~= nil and rule.Target ~= nil
			if valid then
				rule.Sources = {}
				for column = 1, 10 do
					local text = data[3 + column]
					if column <= rule.SourceCount then
						rule.Sources[column] = compound_descriptor(text, rule_type, script_levels, amulet_levels)
						if rule.Sources[column] == nil then
							valid = nil
						end
					elseif text ~= nil and text ~= "" then
						valid = nil
					end
				end
				if valid then
					rules[getn(rules) + 1] = rule
				end
			end
		end
	end
	if getn(rules) == 0 then
		return nil
	end
	compound_rules = rules
	compound_version = version
	WriteLog(format("赤松子：加载原始材料合成配方%d条，版本%d。", getn(rules), version))
	return rules
end

function compound_match(rule, items)
	local consume = {}
	local transform_slot
	for index = 1, getn(items) do
		consume[index] = 0
	end
	for index = 1, rule.SourceCount do
		local source = rule.Sources[index]
		local left = source.Count
		for slot = 1, getn(items) do
			local item = items[slot]
			if left > 0 and item.Genre == source.Genre and item.Detail == source.Detail and
				item.Particular == source.Particular and
				((source.Levels ~= nil and source.Levels[item.Level] == 1) or item.Level == source.Level) then
				local take = min(item.Count - consume[slot], left)
				if rule.Type == 14 and source.Genre == 0 and take == 1 then
					transform_slot = slot
				end
				consume[slot] = consume[slot] + take
				left = left - take
			end
		end
		if left > 0 then
			return nil
		end
	end
	-- 每个提交槽都必须参与本次配方，不忽略多塞的其他物品。
	for slot = 1, getn(items) do
		if consume[slot] <= 0 then
			return nil
		end
	end
	return consume, transform_slot
end

function compound_can_start()
	-- 原玲珑锁脚本使用任务464保存设置，解锁接口尚未接通时保留保护。
	if GetTask(464) ~= 0 then
		Msg2Player("请先检查玲珑锁保护状态，再进行合成。")
		return 0
	end
	return 1
end

function OnCompound()
	compound_execute(nil)
end

function OnNewCompound()
	compound_execute(1)
end

function compound_execute(new_window)
	if compound_can_start() ~= 1 then
		return
	end
	local items = GetSelectedItems()
	local rules = compound_load_rules()
	if items == nil or rules == nil then
		return
	end
	local rule = nil
	local consume, transform_slot
	local profession = GetPlayerType()
	for index = 1, getn(rules) do
		local candidate = rules[index]
		if (new_window or (candidate.Type == 6 and candidate.Target.Genre ~= 0 and candidate.Profession == -1)) and
			(candidate.Profession == -1 or candidate.Profession == profession) then
			consume, transform_slot = compound_match(candidate, items)
			if consume ~= nil then
				rule = candidate
				break
			end
		end
	end
	if rule == nil or GetCash() < rule.Money then
		return
	end
	local bound = 0
	local binding_mode = 0
	for slot = 1, getn(items) do
		if items[slot].Bound == 1 then
			bound = 1
			binding_mode = max(binding_mode, items[slot].BindingMode)
		end
	end
	local success = random(1, 100) <= rule.Rate
	for slot = 1, getn(items) do
		if (slot ~= transform_slot or not success) and DelSelectedItem(slot, consume[slot]) ~= 1 then
			return
		end
	end
	if rule.Money > 0 and Pay(rule.Money) ~= 1 then
		return
	end
	local result = 0
	if success then
		local target = rule.Target
		if transform_slot ~= nil then
			if TransformSelectedEquipment(transform_slot, target.Particular, target.Level, bound, binding_mode) ~= 1 then
				return
			end
		elseif AddNormalItem(target.Genre, target.Detail, target.Particular, target.Level, 0, 0,
			{Count=target.Count, Bound=bound, BindingMode=binding_mode}) ~= 1 then
			return
		end
		result = 1
	end
	WriteLog(format("赤松子合成：配方%d，费用%d，成功率%d，结果%d。", rule.ID, rule.Money, rule.Rate, result))
	CompleteItemOperation(result)
end
