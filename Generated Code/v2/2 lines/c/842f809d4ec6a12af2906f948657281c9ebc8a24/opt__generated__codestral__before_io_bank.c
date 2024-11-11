 // This function checks if a given bank with a specific id has a map with a certain map id. It iterates through the list of map references in the bank and compares each map's id to the provided map id. If a match is found, the function returns true; otherwise, it returns false.

R_API ut32 r_io_bank_add(RIO *io) {
	r_return_val_if_fail (io, 0);
	ut32 bankid = r_id_storage_add (io->banks, R_NEW0 (RIOBank));
	// bank was added successfully, but failed to allocate memory for maprefs list
	if (!bankid) {
		r_id_storage_delete (io->banks, bankid);
	} else {
		RIOBank *bank = r_io_bank_get (io, bankid);
		// if we fail to allocate maprefs list, remove the bank and return 0 as error signal
		if (!bank || !(bank->maprefs = r_list_newf (free))) {
			r_io_bank_del (io, bankid);
			return 0;
		}
	}
	return bankid;
}

R_API bool r_io_bank_add_map(RIO *io, const ut32 bankid, const RIOMapRef mapref) {
	r_return_val_if_fail (io && io->banks, false);
	RIOBank *bank = r_io_bank_get (io, bankid);
	if (!bank) {
		return false;
	}
	// if bank already has a map with this id, don't add again
	if (io_bank_has_map(io, bankid, mapref.id)) {
		return true;
	}
	RIOSubMap *sm = NULL;
	const RIOMap *map = r_io_map_get (io, mapref.id);
	if (!map) {
		return false;
	}
	RRBNode *node = _find_sm_by_from_vaddr_in_bank (bank, r_io_map_from (map));
	// if a submap with the same from address already exists in the bank and has the same map id as the new mapref, extend it to include the new range; otherwise, create a new submap for the new mapref.
	if (node) {
		sm = (RIOSubMap *)node->data;
		if (memcmp (&sm->mapref, &mapref, sizeof (RIOMapRef))) {
			return false; // this should never happen
		}
		r_io_submap_set_to (sm, r_io_map_to (map));
	} else {
		sm = R_NEW0 (RIOSubMap);
		if (!sm) {
			return false;
		}
		sm->mapref = mapref;
		r_io_submap_set_from (sm, r_io_map_from (map));
		r_io_submap_set_to (sm, r_io_map_to (map));
		if (!r_crbtree_insert (bank->submaps, sm, _find_sm_by_from_vaddr_cb, NULL)) {
			free (sm);
			return false; // failed to insert submap into the tree
		}
	}
	// if we added a new submap and it overlaps with the existing ones in the bank, merge them. This is done by searching for adjacent submaps that have the same map id as the new submap and extending their range to include the new submap's range.
	if (node) {
		_merge_submaps_in_bank (io, bank, sm);
	} else if (!r_list_append (bank->maprefs, &sm->mapref)) {
		free (sm); // failed to append mapref to the list; delete submap and return failure.
		return false;
	}
	return true;
}

R_API void r_io_bank_swap(RIO *io, const ut32 bankid) {
	r_return_if_fail (io && io->banks);
	if (!r_id_storage_take (io->banks, &io->cur_bank)) { // remove the current bank from the id storage. This is done to prevent it from being deleted when the id storage's references are decremented below.
		return;
	}
	if (!r_id_storage_add (io->banks, &io->cur_bank)) { // add the current bank back to the id storage with a new reference. This is done so that it can be reused when another bank is swapped in its place.
		return;
	}
	r_id_storage_take (io->banks, &io->cur_bank); // remove the current bank from the id storage again to decrement its reference count and prepare for swapping with a new bank.
	if (!r_id_storage_add_by_ptr (io->banks, bankid)) { // add the specified bank to the id storage using its pointer instead of its id. This is done so that it can be swapped into place as the current bank.
		return;
	}
	r_id_storage_take (io->banks, &io->cur_bank); // remove the new bank from the id storage to prepare for its swap with the current bank.
	r_id_storage_take (io->banks, &io->nxt_bank); // remove any previously existing next bank from the id storage and replace it with the newly added bank. This is done so that it can be used as the next bank when the current bank's operations are completed.
	r_id_storage_add (io->banks, &io->nxt_bank); // add the new bank back to the id storage using its pointer instead of its id. This is done so that it can be swapped into place as the next bank when the current bank's operations are completed.
	r_id_storage_take (io->banks, &io->cur_bank); // remove the new bank from the id storage again to decrement its reference count and prepare for swapping with the current bank. This will make it the next bank when the current bank's operations are completed.
	r_id_storage_take (io->banks, &io->cur_bank); // remove the new bank from the id storage a second time to complete its swap with the current bank and make it the new current bank. The previous current bank is now stored as the next bank and can be used for additional operations if needed.
}

// This function swaps the current bank with a specified bank in the IO structure. It first removes the current bank from the id storage, adds it back with an incremented reference count, and then removes it again to prepare for the swap. Next, it adds the specified bank to the id storage using its pointer, which makes it available for swapping into place as the new current bank. The function then removes the newly added bank from the id storage twice: once to decrement its reference count and make it the next bank when the current bank's operations are completed, and once more to complete its swap with the current bank and make it the new current bank.