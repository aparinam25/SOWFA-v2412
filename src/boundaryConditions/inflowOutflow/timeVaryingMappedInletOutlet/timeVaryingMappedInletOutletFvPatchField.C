/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2011-2018 OpenFOAM Foundation
     \\/     M anipulation  |
-------------------------------------------------------------------------------
    Modified for OpenFOAM v2412 (ESI) by the SOWFA-v2412 port, 2026
-------------------------------------------------------------------------------
License
    This file is part of OpenFOAM.

    OpenFOAM is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    OpenFOAM is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
    for more details.

    You should have received a copy of the GNU General Public License
    along with OpenFOAM.  If not, see <http://www.gnu.org/licenses/>.


\*---------------------------------------------------------------------------*/

#include "timeVaryingMappedInletOutletFvPatchField.H"
#include "Time.H"

// * * * * * * * * * * * * Private Member Functions  * * * * * * * * * * * * //

template<class Type>
Foam::autoPtr<Foam::PatchFunction1Types::MappedFile<Type>>
Foam::timeVaryingMappedInletOutletFvPatchField<Type>::cloneMapped
(
    const timeVaryingMappedInletOutletFvPatchField<Type>& ptf
) const
{
    if (!ptf.mappedValue_)
    {
        return nullptr;
    }
    return autoPtr<PatchFunction1Types::MappedFile<Type>>
    (
        new PatchFunction1Types::MappedFile<Type>
        (
            ptf.mappedValue_(),
            this->patch().patch()
        )
    );
}


// * * * * * * * * * * * * * * * * Constructors  * * * * * * * * * * * * * * //

template<class Type>
Foam::timeVaryingMappedInletOutletFvPatchField<Type>::
timeVaryingMappedInletOutletFvPatchField
(
    const fvPatch& p,
    const DimensionedField<Type, volMesh>& iF
)
:
    mixedFvPatchField<Type>(p, iF),
    phiName_("phi"),
    fixesValue_(false),
    mappedValue_()
{
    this->refValue() = Zero;
    this->refGrad() = Zero;
    this->valueFraction() = 0.0;
}


template<class Type>
Foam::timeVaryingMappedInletOutletFvPatchField<Type>::
timeVaryingMappedInletOutletFvPatchField
(
    const fvPatch& p,
    const DimensionedField<Type, volMesh>& iF,
    const dictionary& dict
)
:
    mixedFvPatchField<Type>(p, iF),
    phiName_(dict.getOrDefault<word>("phi", "phi")),
    fixesValue_(dict.getOrDefault<bool>("fixesValue", false)),
    mappedValue_
    (
        new PatchFunction1Types::MappedFile<Type>
        (
            p.patch(),
            "uniformValue",
            dict,
            iF.name(),          // field table name
            true                // face values
        )
    )
{
    if (dict.found("format"))
    {
        WarningInFunction
            << "Patch " << p.name() << ": keyword 'format' is ignored in "
            << "the v2412 port; the format is detected from the file header."
            << endl;
    }

    this->refGrad() = Zero;

    if (dict.found("refValue"))
    {
        this->refValue() = Field<Type>("refValue", dict, p.size());
    }
    else
    {
        updateFixedValue();
    }

    if (dict.found("valueFraction"))
    {
        this->valueFraction() = scalarField("valueFraction", dict, p.size());
    }
    else
    {
        this->valueFraction() = 1.0;
    }

    // phi does not exist yet at construction, so do not call evaluate()
    // (see SOWFA-6 README). Use the supplied value or the mapped data.
    if (!this->readValueEntry(dict))
    {
        fvPatchField<Type>::operator==(this->refValue());
    }
}


template<class Type>
Foam::timeVaryingMappedInletOutletFvPatchField<Type>::
timeVaryingMappedInletOutletFvPatchField
(
    const timeVaryingMappedInletOutletFvPatchField<Type>& ptf,
    const fvPatch& p,
    const DimensionedField<Type, volMesh>& iF,
    const fvPatchFieldMapper& mapper
)
:
    mixedFvPatchField<Type>(ptf, p, iF, mapper),
    phiName_(ptf.phiName_),
    fixesValue_(ptf.fixesValue_),
    mappedValue_
    (
        ptf.mappedValue_
      ? new PatchFunction1Types::MappedFile<Type>(ptf.mappedValue_(), p.patch())
      : nullptr
    )
{}


template<class Type>
Foam::timeVaryingMappedInletOutletFvPatchField<Type>::
timeVaryingMappedInletOutletFvPatchField
(
    const timeVaryingMappedInletOutletFvPatchField<Type>& ptf
)
:
    mixedFvPatchField<Type>(ptf),
    phiName_(ptf.phiName_),
    fixesValue_(ptf.fixesValue_),
    mappedValue_(cloneMapped(ptf))
{}


template<class Type>
Foam::timeVaryingMappedInletOutletFvPatchField<Type>::
timeVaryingMappedInletOutletFvPatchField
(
    const timeVaryingMappedInletOutletFvPatchField<Type>& ptf,
    const DimensionedField<Type, volMesh>& iF
)
:
    mixedFvPatchField<Type>(ptf, iF),
    phiName_(ptf.phiName_),
    fixesValue_(ptf.fixesValue_),
    mappedValue_(cloneMapped(ptf))
{}


// * * * * * * * * * * * * * * * Member Functions  * * * * * * * * * * * * * //

template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::autoMap
(
    const fvPatchFieldMapper& m
)
{
    mixedFvPatchField<Type>::autoMap(m);
    if (mappedValue_)
    {
        mappedValue_->autoMap(m);
    }
}


template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::rmap
(
    const fvPatchField<Type>& ptf,
    const labelList& addr
)
{
    mixedFvPatchField<Type>::rmap(ptf, addr);

    const auto& tiptf =
        refCast<const timeVaryingMappedInletOutletFvPatchField<Type>>(ptf);

    if (mappedValue_ && tiptf.mappedValue_)
    {
        mappedValue_->rmap(tiptf.mappedValue_(), addr);
    }
}


template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::updateInletOutlet()
{
    const auto* phiPtr =
        this->db().template findObject<surfaceScalarField>(phiName_);

    if (!phiPtr)
    {
        // No flux yet (e.g. start-up): treat as inflow everywhere
        this->valueFraction() = 1.0;
        return;
    }

    const fvsPatchField<scalar>& phip =
        phiPtr->boundaryField()[this->patch().index()];

    // pos0 returns 1 for phi >= 0 (outflow) -> zero-gradient
    this->valueFraction() = 1.0 - pos0(phip);
}


template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::updateFixedValue()
{
    if (!mappedValue_)
    {
        return;
    }

    const scalar t = this->db().time().timeOutputValue();
    this->refValue() = mappedValue_->value(t);

    if (debug)
    {
        Pout<< "updateFixedValue : " << this->patch().name()
            << " refValue min:" << gMin(this->refValue())
            << " max:" << gMax(this->refValue())
            << " avg:" << gAverage(this->refValue()) << endl;
    }
}


template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::updateCoeffs()
{
    if (this->updated())
    {
        return;
    }

    updateInletOutlet();
    updateFixedValue();
    this->refGrad() = Zero;

    if (debug)
    {
        Info<< "[TVMIO] " << this->patch().name()
            << " avg valueFraction = " << gAverage(this->valueFraction())
            << endl;
    }

    mixedFvPatchField<Type>::updateCoeffs();
}


template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::write
(
    Ostream& os
) const
{
    fvPatchField<Type>::write(os);
    os.writeEntryIfDifferent<word>("phi", "phi", phiName_);
    os.writeEntryIfDifferent<bool>("fixesValue", false, fixesValue_);
    if (mappedValue_)
    {
        mappedValue_->writeData(os);
    }
    this->refValue().writeEntry("refValue", os);
    this->valueFraction().writeEntry("valueFraction", os);
    fvPatchField<Type>::writeValueEntry(os);
}


// * * * * * * * * * * * * * * * Member Operators  * * * * * * * * * * * * * //

template<class Type>
void Foam::timeVaryingMappedInletOutletFvPatchField<Type>::operator=
(
    const fvPatchField<Type>& ptf
)
{
    // Plain assignment so bound() updates boundary values (SOWFA-6 note)
    fvPatchField<Type>::operator=(ptf);
}


// ************************************************************************* //
